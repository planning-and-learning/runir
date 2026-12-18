// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_QUERY_CONSTRUCTION_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_QUERY_CONSTRUCTION_HPP_

#include "runir/kr/relational/expression/syntax/query_view.hpp"

#include <algorithm>
#include <concepts>
#include <ranges>
#include <runir/kr/relational/semantics/plan_construction.hpp>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/predicate_view.hpp>
#include <tyr/formalism/repository.hpp>  // reads a predicate through it: its members declared instantiated in tyr
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <variant>
#include <vector>
#include <yggdrasil/formalism/relation_view.hpp>

namespace runir::kr::relational::expression::detail
{

/// The column labels of query columns, given as their indices or their views.
template<std::ranges::sized_range R>
urd::Store<urd::sequence<urd::index<ygg::Column>>> query_labels(const R& columns)
{
    urd::Store<urd::sequence<urd::index<ygg::Column>>> labels;
    labels.reserve(std::ranges::size(columns));
    for (const auto& column : columns)
        labels.emplace_back(urd::detail::as_member<urd::index<QueryColumn>>(column).value);
    return labels;
}

/// Object columns labeled by the query columns, validated.
inline urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> query_columns(const urd::Store<urd::sequence<urd::index<QueryColumn>>, urd::flat>& columns)
{
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> result;
    for (const auto column : columns)
        result.push_back(ygg::ColumnLayout { urd::index<ygg::Column>(column.value), ygg::type_id<urd::index<tyr::formalism::Object>> });
    ygg::validate_columns({ result.data(), result.size() });
    return result;
}

inline void require_query_arity(size_t actual, size_t expected)
{
    if (actual != expected)
        throw std::invalid_argument("Query: column count does not match arity.");
}

/// Rejects an order that does not list every input column exactly once, naming the offending column.
void require_generic_join_order(std::string_view name,
                                const urd::Store<urd::sequence<urd::index<QueryColumn>>, urd::flat>& order,
                                const urd::Store<urd::sequence<urd::index<QueryColumn>>>& input_columns,
                                const Repository& repository);

const urd::Store<urd::sequence<urd::index<QueryColumn>>, urd::flat>& get_query_columns(urd::index<Query<>> index, const Repository& repository);

// infer_is_static: one overload per query shape (as data<>). Static means constant for a fixed task, including its goal
// and object universe; an operand's staticness is stored on it (interned before its parent), an input is static as its
// bound feature.

template<tyr::formalism::FactKind K, typename C>
bool infer_is_static(urd::index_view<Query<AtomicStateTag<K>>, C>)
{ return std::same_as<K, tyr::formalism::StaticTag>; }

template<tyr::formalism::FactKind K, typename C>
bool infer_is_static(urd::index_view<Query<AtomicGoalTag<K>>, C>)
{ return true; }

template<QueryInputTag Tag, typename C>
bool infer_is_static(urd::index_view<Query<Tag>, C> query)
{ return query.input().feature().is_static(); }

template<typename C>
bool infer_is_static(urd::index_view<Query<QueryJoinTag>, C> query)
{ return query.left_operand().is_static() && query.right_operand().is_static(); }

template<typename Tag, typename C>
    requires boost::mp11::mp_set_contains<QuerySetTags, Tag>::value
bool infer_is_static(urd::index_view<Query<Tag>, C> query)
{ return query.left_operand().is_static() && query.right_operand().is_static(); }

template<typename C>
bool infer_is_static(urd::index_view<Query<QueryProjectTag>, C> query)
{ return query.operand().is_static(); }

template<typename C>
bool infer_is_static(urd::index_view<Query<QueryRenameTag>, C> query)
{ return query.operand().is_static(); }

template<typename C>
bool infer_is_static(urd::index_view<Query<QuerySelectEqualTag>, C> query)
{ return query.operand().is_static(); }

template<typename C>
bool infer_is_static(urd::index_view<Query<QuerySelectValueTag>, C> query)
{ return query.operand().is_static(); }

template<typename C>
bool infer_is_static(urd::index_view<Query<QueryGenericJoinTag>, C> query)
{ return std::ranges::all_of(query.args(), [](auto child) { return child.is_static(); }); }

template<typename C>
bool infer_is_static(urd::index_view<Query<QueryEmptyTag>, C>)
{ return true; }

template<typename T, typename Repository>
void prepare_for_insert(const Repository&, urd::data<T>&)
{
}

void prepare_for_insert(const Repository& repository, urd::data<Query<>>& data);

/// The repository is a template parameter so that the body is checked once the repository is complete.
template<typename Tag, typename Repository>
    requires(!std::same_as<Tag, void>)
void prepare_for_insert(const Repository& repository, urd::data<Query<Tag>>& data)
{
    if constexpr (std::same_as<Tag, QueryJoinTag>)
    {
        const auto lhs = schema_of(urd::resolve(data.left_operand, repository));
        const auto rhs = schema_of(urd::resolve(data.right_operand, repository));
        data.plan = runir::kr::relational::make_join_plan(lhs, rhs);
        data.columns.clear();
        data.columns.reserve(data.plan.output_columns.size());
        for (const auto column : data.plan.output_columns)
            data.columns.push_back(urd::index<QueryColumn>(column.label.value));
    }
    else if constexpr (std::same_as<Tag, QueryProjectTag>)
    {
        const auto arg = schema_of(urd::resolve(data.operand, repository));
        data.plan = runir::kr::relational::make_projection_plan(arg, query_labels(data.columns));
    }
    else if constexpr (std::same_as<Tag, QueryGenericJoinTag>)
    {
        if (data.args.size() < 2)
            throw std::invalid_argument("q_generic_join: requires at least two input queries.");
        urd::Store<urd::sequence<urd::Store<urd::sequence<ygg::ColumnLayout>>>> inputs;
        urd::Store<urd::sequence<urd::index<QueryColumn>>> input_columns;
        for (const auto arg : data.args)
        {
            const auto schema = schema_of(urd::resolve(arg, repository));
            inputs.emplace_back(schema.begin(), schema.end());
            for (const auto column : get_query_columns(arg, repository))
                if (std::ranges::find(input_columns, column) == input_columns.end())
                    input_columns.push_back(column);
        }
        require_generic_join_order("variable order", data.variable_order, input_columns, repository);
        require_generic_join_order("output order", data.output_order, input_columns, repository);
        data.plan = runir::kr::relational::make_generic_join_plan(inputs, query_labels(data.variable_order), query_labels(data.output_order));
        data.columns = data.output_order;
    }
    else if constexpr (std::same_as<Tag, QueryUnionTag> || std::same_as<Tag, QueryDifferenceTag>)
    {
        const auto lhs = schema_of(urd::resolve(data.left_operand, repository));
        const auto rhs = schema_of(urd::resolve(data.right_operand, repository));
        if (!std::ranges::equal(lhs, rhs))
            throw std::invalid_argument("Query: union and difference require identical ordered columns.");
        data.columns = get_query_columns(data.left_operand, repository);
        data.plan = runir::kr::relational::make_set_plan(lhs, rhs);
    }
    else if constexpr (std::same_as<Tag, QuerySelectEqualTag>)
    {
        data.columns = get_query_columns(data.operand, repository);
        data.plan = runir::kr::relational::make_select_equal_plan(schema_of(urd::resolve(data.operand, repository)),
                                                                urd::index<ygg::Column>(data.left_column.value),
                                                                urd::index<ygg::Column>(data.right_column.value));
    }
    else if constexpr (std::same_as<Tag, QuerySelectValueTag>)
    {
        data.columns = get_query_columns(data.operand, repository);
        data.plan = runir::kr::relational::make_select_value_plan(schema_of(urd::resolve(data.operand, repository)),
                                                                urd::index<ygg::Column>(data.column.value),
                                                                ygg::type_id<urd::index<tyr::formalism::Object>>,
                                                                ygg::encode_value(data.object));
    }
    else
    {
        data.schema = query_columns(data.columns);
        const auto arity = data.schema.size();
        if constexpr (is_atomic_state_tag_v<Tag> || is_atomic_goal_tag_v<Tag>)
            require_query_arity(arity, urd::resolve(data.predicate, repository.template get<tyr::formalism::Repository>()).arity());
        else if constexpr (std::same_as<Tag, InputTag<runir::kr::features::BooleanTag>>)
            require_query_arity(arity, 0);
        else if constexpr (std::same_as<Tag, InputTag<runir::kr::features::NumericalTag>>)
            require_query_arity(arity, 1);
        else if constexpr (std::same_as<Tag, QueryRenameTag>)
            require_query_arity(arity, schema_of(urd::resolve(data.operand, repository)).size());
    }
}

}  // namespace runir::kr::relational::expression::detail

#endif
