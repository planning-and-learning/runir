// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_QUERY_DATA_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_QUERY_DATA_HPP_

#include "runir/kr/relational/inputs/syntax/input_data.hpp"
#include "runir/kr/relational/expression/declarations.hpp"

#include <boost/mp11.hpp>
#include <cista/containers/string.h>
#include <cista/containers/variant.h>
#include <cstddef>
#include <optional>
#include <runir/kr/relational/semantics/generic_join_plan_data.hpp>
#include <runir/kr/relational/semantics/plan_data.hpp>
#include <tuple>
#include <tyr/formalism/declarations.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace runir::kr::relational::expression
{

/// The concrete query a query holds: one of the query constructors.
using QueryVariant = urd::index_variant<boost::mp11::mp_transform<Query, QueryConstructorTags>>;


}  // namespace runir::kr::relational::expression

namespace urd
{

template<>
struct data<runir::kr::relational::expression::QueryColumn>
{
    urd::key<runir::kr::relational::expression::QueryColumn> index;
    urd::flat_string name {};

    data() = default;

    explicit data(urd::flat_string name_) : index(), name(std::move(name_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"name", &data::name>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::expression::QueryColumn> key() const noexcept { return urd::key<runir::kr::relational::expression::QueryColumn>(index); }
};

// A query's derived fields (its schema, or its columns and plan, and a query's is_static) are computed from its other
// fields and its children before it is interned (detail::prepare). They are stored, but do not identify it.
template<>
struct data<runir::kr::relational::expression::Query<void>>
{
    urd::key<runir::kr::relational::expression::Query<>> index;
    runir::kr::relational::expression::QueryVariant variant;
    bool is_static = false;

    data() = default;

    data(runir::kr::relational::expression::QueryVariant variant_, bool is_static_) : index(), variant(std::move(variant_)), is_static(is_static_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"variant", &data::variant>, urd::field<"is_static", &data::is_static>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::variant> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::expression::Query<>> key() const noexcept { return urd::key<runir::kr::relational::expression::Query<>>(index); }
};

template<typename T>
struct data<runir::kr::relational::expression::Query<runir::kr::relational::expression::AtomicStateTag<T>>>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::AtomicStateTag<T>>> index;
    urd::index<tyr::formalism::Predicate<T>> predicate {};
    urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns {};
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema {};

    data() = default;

    data(urd::index<tyr::formalism::Predicate<T>> predicate_,
         urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns_,
         urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema_) :
        index(),
        predicate(predicate_),
        columns(std::move(columns_)),
        schema(std::move(schema_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"predicate", &data::predicate>, urd::field<"columns", &data::columns>, urd::field<"schema", &data::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::predicate, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::AtomicStateTag<T>>> key() const noexcept
    { return urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::AtomicStateTag<T>>>(index); }
};

template<typename T>
struct data<runir::kr::relational::expression::Query<runir::kr::relational::expression::AtomicGoalTag<T>>>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::AtomicGoalTag<T>>> index;
    urd::index<tyr::formalism::Predicate<T>> predicate {};
    bool polarity {};
    urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns {};
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema {};

    data() = default;

    data(urd::index<tyr::formalism::Predicate<T>> predicate_,
         bool polarity_,
         urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns_,
         urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema_) :
        index(),
        predicate(predicate_),
        polarity(polarity_),
        columns(std::move(columns_)),
        schema(std::move(schema_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"predicate", &data::predicate>,
                           urd::field<"polarity", &data::polarity>,
                           urd::field<"columns", &data::columns>,
                           urd::field<"schema", &data::schema>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::predicate, &data::polarity, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::AtomicGoalTag<T>>> key() const noexcept
    { return urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::AtomicGoalTag<T>>>(index); }
};

/// An input leaf: its input, read in the given columns.
template<runir::kr::relational::expression::QueryInputTag Tag>
struct data<runir::kr::relational::expression::Query<Tag>>
{
    urd::key<runir::kr::relational::expression::Query<Tag>> index;
    urd::index<runir::kr::relational::expression::Input<Tag>> input {};
    urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns {};
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema {};

    data() = default;

    data(urd::index<runir::kr::relational::expression::Input<Tag>> input_,
         urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns_,
         urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema_) :
        index(),
        input(input_),
        columns(std::move(columns_)),
        schema(std::move(schema_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"input", &data::input>, urd::field<"columns", &data::columns>, urd::field<"schema", &data::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::input, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::expression::Query<Tag>> key() const noexcept { return urd::key<runir::kr::relational::expression::Query<Tag>>(index); }
};

template<>
struct data<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryJoinTag>>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryJoinTag>> index;
    urd::index<runir::kr::relational::expression::Query<>> left_operand {};
    urd::index<runir::kr::relational::expression::Query<>> right_operand {};
    urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns {};
    urd::data<runir::kr::relational::JoinPlan> plan {};

    data() = default;

    data(urd::index<runir::kr::relational::expression::Query<>> left_operand_,
         urd::index<runir::kr::relational::expression::Query<>> right_operand_,
         urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns_,
         urd::data<runir::kr::relational::JoinPlan> plan_) :
        index(),
        left_operand(left_operand_),
        right_operand(right_operand_),
        columns(std::move(columns_)),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"left_operand", &data::left_operand>,
                           urd::field<"right_operand", &data::right_operand>,
                           urd::field<"columns", &data::columns>,
                           urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::left_operand, &data::right_operand> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryJoinTag>> key() const noexcept
    { return urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryJoinTag>>(index); }
};

template<typename Tag>
    requires boost::mp11::mp_set_contains<runir::kr::relational::expression::QuerySetTags, Tag>::value
struct data<runir::kr::relational::expression::Query<Tag>>
{
    urd::key<runir::kr::relational::expression::Query<Tag>> index;
    urd::index<runir::kr::relational::expression::Query<>> left_operand {};
    urd::index<runir::kr::relational::expression::Query<>> right_operand {};
    urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns {};
    urd::data<runir::kr::relational::SetPlan> plan {};

    data() = default;

    data(urd::index<runir::kr::relational::expression::Query<>> left_operand_,
         urd::index<runir::kr::relational::expression::Query<>> right_operand_,
         urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns_,
         urd::data<runir::kr::relational::SetPlan> plan_) :
        index(),
        left_operand(left_operand_),
        right_operand(right_operand_),
        columns(std::move(columns_)),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"left_operand", &data::left_operand>,
                           urd::field<"right_operand", &data::right_operand>,
                           urd::field<"columns", &data::columns>,
                           urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::left_operand, &data::right_operand> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::expression::Query<Tag>> key() const noexcept { return urd::key<runir::kr::relational::expression::Query<Tag>>(index); }
};

template<>
struct data<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryProjectTag>>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryProjectTag>> index;
    urd::index<runir::kr::relational::expression::Query<>> operand {};
    urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns {};
    urd::data<runir::kr::relational::ProjectionPlan> plan {};

    data() = default;

    data(urd::index<runir::kr::relational::expression::Query<>> operand_,
         urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns_,
         urd::data<runir::kr::relational::ProjectionPlan> plan_) :
        index(),
        operand(operand_),
        columns(std::move(columns_)),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &data::operand>, urd::field<"columns", &data::columns>, urd::field<"plan", &data::plan>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryProjectTag>> key() const noexcept
    { return urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryProjectTag>>(index); }
};

template<>
struct data<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryRenameTag>>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryRenameTag>> index;
    urd::index<runir::kr::relational::expression::Query<>> operand {};
    urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns {};
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema {};

    data() = default;

    data(urd::index<runir::kr::relational::expression::Query<>> operand_,
         urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns_,
         urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema_) :
        index(),
        operand(operand_),
        columns(std::move(columns_)),
        schema(std::move(schema_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &data::operand>, urd::field<"columns", &data::columns>, urd::field<"schema", &data::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryRenameTag>> key() const noexcept
    { return urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryRenameTag>>(index); }
};

template<>
struct data<runir::kr::relational::expression::Query<runir::kr::relational::expression::QuerySelectEqualTag>>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QuerySelectEqualTag>> index;
    urd::index<runir::kr::relational::expression::Query<>> operand {};
    urd::index<runir::kr::relational::expression::QueryColumn> left_column {};
    urd::index<runir::kr::relational::expression::QueryColumn> right_column {};
    urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns {};
    urd::data<runir::kr::relational::SelectEqualPlan> plan {};

    data() = default;

    data(urd::index<runir::kr::relational::expression::Query<>> operand_,
         urd::index<runir::kr::relational::expression::QueryColumn> left_column_,
         urd::index<runir::kr::relational::expression::QueryColumn> right_column_,
         urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns_,
         urd::data<runir::kr::relational::SelectEqualPlan> plan_) :
        index(),
        operand(operand_),
        left_column(left_column_),
        right_column(right_column_),
        columns(std::move(columns_)),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operand", &data::operand>,
                           urd::field<"left_column", &data::left_column>,
                           urd::field<"right_column", &data::right_column>,
                           urd::field<"columns", &data::columns>,
                           urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::left_column, &data::right_column> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QuerySelectEqualTag>> key() const noexcept
    { return urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QuerySelectEqualTag>>(index); }
};

template<>
struct data<runir::kr::relational::expression::Query<runir::kr::relational::expression::QuerySelectValueTag>>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QuerySelectValueTag>> index;
    urd::index<runir::kr::relational::expression::Query<>> operand {};
    urd::index<runir::kr::relational::expression::QueryColumn> column {};
    urd::index<tyr::formalism::Object> object {};
    urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns {};
    urd::data<runir::kr::relational::SelectValuePlan> plan {};

    data() = default;

    data(urd::index<runir::kr::relational::expression::Query<>> operand_,
         urd::index<runir::kr::relational::expression::QueryColumn> column_,
         urd::index<tyr::formalism::Object> object_,
         urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns_,
         urd::data<runir::kr::relational::SelectValuePlan> plan_) :
        index(),
        operand(operand_),
        column(column_),
        object(object_),
        columns(std::move(columns_)),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operand", &data::operand>,
                           urd::field<"column", &data::column>,
                           urd::field<"object", &data::object>,
                           urd::field<"columns", &data::columns>,
                           urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::column, &data::object> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QuerySelectValueTag>> key() const noexcept
    { return urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QuerySelectValueTag>>(index); }
};

template<>
struct data<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryGenericJoinTag>>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryGenericJoinTag>> index;
    urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::Query<>>>, urd::flat> args {};
    urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> variable_order {};
    urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> output_order {};
    urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns {};
    urd::data<runir::kr::relational::GenericJoinPlan> plan {};

    data() = default;

    data(urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::Query<>>>, urd::flat> args_,
         urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> variable_order_,
         urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> output_order_,
         urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns_,
         urd::data<runir::kr::relational::GenericJoinPlan> plan_) :
        index(),
        args(std::move(args_)),
        variable_order(std::move(variable_order_)),
        output_order(std::move(output_order_)),
        columns(std::move(columns_)),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"args", &data::args>,
                           urd::field<"variable_order", &data::variable_order>,
                           urd::field<"output_order", &data::output_order>,
                           urd::field<"columns", &data::columns>,
                           urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::args, &data::variable_order, &data::output_order> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryGenericJoinTag>> key() const noexcept
    { return urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryGenericJoinTag>>(index); }
};

template<>
struct data<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryEmptyTag>>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryEmptyTag>> index;
    urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns {};
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema {};

    data() = default;

    data(urd::Store<urd::sequence<urd::index<runir::kr::relational::expression::QueryColumn>>, urd::flat> columns_,
         urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema_) :
        index(),
        columns(std::move(columns_)),
        schema(std::move(schema_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"columns", &data::columns>, urd::field<"schema", &data::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryEmptyTag>> key() const noexcept
    { return urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryEmptyTag>>(index); }
};

}  // namespace urd

#endif
