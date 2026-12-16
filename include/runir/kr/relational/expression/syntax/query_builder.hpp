// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_QUERY_BUILDER_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_QUERY_BUILDER_HPP_

#include "runir/kr/relational/inputs/syntax/input_builder.hpp"
#include "runir/kr/relational/expression/syntax/query_data.hpp"
#include "runir/kr/relational/expression/syntax/query_view.hpp"

#include <optional>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/object_builder.hpp>
#include <tyr/formalism/predicate_builder.hpp>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace urd
{

/// The builder of QueryColumn: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::expression::QueryColumn, C>
{
    urd::key<runir::kr::relational::expression::QueryColumn> index;
    urd::flat_string name;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"name", &builder::name>> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::expression::Query<void>, C>
{
    urd::key<runir::kr::relational::expression::Query<>> index;
    urd::child_variant<boost::mp11::mp_transform<::runir::kr::relational::expression::Query, ::runir::kr::relational::expression::QueryConstructorTags>, C> variant;
    bool is_static {};

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"variant", &builder::variant>, urd::field<"is_static", &builder::is_static>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::variant> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename T, typename C>
struct builder<runir::kr::relational::expression::Query<runir::kr::relational::expression::AtomicStateTag<T>>, C>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::AtomicStateTag<T>>> index;
    urd::child<tyr::formalism::Predicate<T>, ::tyr::formalism::Repository> predicate;
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::QueryColumn, C>>> columns;
    urd::Store<urd::sequence<ygg::ColumnLayout>> schema;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"predicate", &builder::predicate>, urd::field<"columns", &builder::columns>, urd::field<"schema", &builder::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::predicate, &builder::columns> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename T, typename C>
struct builder<runir::kr::relational::expression::Query<runir::kr::relational::expression::AtomicGoalTag<T>>, C>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::AtomicGoalTag<T>>> index;
    urd::child<tyr::formalism::Predicate<T>, ::tyr::formalism::Repository> predicate;
    bool polarity {};
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::QueryColumn, C>>> columns;
    urd::Store<urd::sequence<ygg::ColumnLayout>> schema;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"predicate", &builder::predicate>,
                           urd::field<"polarity", &builder::polarity>,
                           urd::field<"columns", &builder::columns>,
                           urd::field<"schema", &builder::schema>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::predicate, &builder::polarity, &builder::columns> {}; }
};

/// The builder of an input: its record's members, each the counterpart of its record's.
template<runir::kr::relational::expression::QueryInputTag Tag, typename C>
struct builder<runir::kr::relational::expression::Query<Tag>, C>
{
    urd::key<runir::kr::relational::expression::Query<Tag>> index;
    urd::child<runir::kr::relational::expression::Input<Tag>, C> input;
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::QueryColumn, C>>> columns;
    urd::Store<urd::sequence<ygg::ColumnLayout>> schema;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"input", &builder::input>, urd::field<"columns", &builder::columns>, urd::field<"schema", &builder::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::input, &builder::columns> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryJoinTag>, C>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryJoinTag>> index;
    urd::child<runir::kr::relational::expression::Query<>, C> left_operand;
    urd::child<runir::kr::relational::expression::Query<>, C> right_operand;
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::QueryColumn, C>>> columns;
    urd::data<runir::kr::relational::JoinPlan> plan;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"left_operand", &builder::left_operand>,
                           urd::field<"right_operand", &builder::right_operand>,
                           urd::field<"columns", &builder::columns>,
                           urd::field<"plan", &builder::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::left_operand, &builder::right_operand> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename Tag, typename C>
    requires boost::mp11::mp_set_contains<runir::kr::relational::expression::QuerySetTags, Tag>::value
struct builder<runir::kr::relational::expression::Query<Tag>, C>
{
    urd::key<runir::kr::relational::expression::Query<Tag>> index;
    urd::child<runir::kr::relational::expression::Query<>, C> left_operand;
    urd::child<runir::kr::relational::expression::Query<>, C> right_operand;
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::QueryColumn, C>>> columns;
    urd::data<runir::kr::relational::SetPlan> plan;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"left_operand", &builder::left_operand>,
                           urd::field<"right_operand", &builder::right_operand>,
                           urd::field<"columns", &builder::columns>,
                           urd::field<"plan", &builder::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::left_operand, &builder::right_operand> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryProjectTag>, C>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryProjectTag>> index;
    urd::child<runir::kr::relational::expression::Query<>, C> operand;
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::QueryColumn, C>>> columns;
    urd::data<runir::kr::relational::ProjectionPlan> plan;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &builder::operand>, urd::field<"columns", &builder::columns>, urd::field<"plan", &builder::plan>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::operand, &builder::columns> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryRenameTag>, C>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryRenameTag>> index;
    urd::child<runir::kr::relational::expression::Query<>, C> operand;
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::QueryColumn, C>>> columns;
    urd::Store<urd::sequence<ygg::ColumnLayout>> schema;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &builder::operand>, urd::field<"columns", &builder::columns>, urd::field<"schema", &builder::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::operand, &builder::columns> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::expression::Query<runir::kr::relational::expression::QuerySelectEqualTag>, C>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QuerySelectEqualTag>> index;
    urd::child<runir::kr::relational::expression::Query<>, C> operand;
    urd::child<runir::kr::relational::expression::QueryColumn, C> left_column;
    urd::child<runir::kr::relational::expression::QueryColumn, C> right_column;
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::QueryColumn, C>>> columns;
    urd::data<runir::kr::relational::SelectEqualPlan> plan;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operand", &builder::operand>,
                           urd::field<"left_column", &builder::left_column>,
                           urd::field<"right_column", &builder::right_column>,
                           urd::field<"columns", &builder::columns>,
                           urd::field<"plan", &builder::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::operand, &builder::left_column, &builder::right_column> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::expression::Query<runir::kr::relational::expression::QuerySelectValueTag>, C>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QuerySelectValueTag>> index;
    urd::child<runir::kr::relational::expression::Query<>, C> operand;
    urd::child<runir::kr::relational::expression::QueryColumn, C> column;
    urd::child<tyr::formalism::Object, ::tyr::formalism::Repository> object;
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::QueryColumn, C>>> columns;
    urd::data<runir::kr::relational::SelectValuePlan> plan;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operand", &builder::operand>,
                           urd::field<"column", &builder::column>,
                           urd::field<"object", &builder::object>,
                           urd::field<"columns", &builder::columns>,
                           urd::field<"plan", &builder::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::operand, &builder::column, &builder::object> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryGenericJoinTag>, C>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryGenericJoinTag>> index;
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::Query<>, C>>> args;
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::QueryColumn, C>>> variable_order;
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::QueryColumn, C>>> output_order;
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::QueryColumn, C>>> columns;
    urd::data<runir::kr::relational::GenericJoinPlan> plan;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"args", &builder::args>,
                           urd::field<"variable_order", &builder::variable_order>,
                           urd::field<"output_order", &builder::output_order>,
                           urd::field<"columns", &builder::columns>,
                           urd::field<"plan", &builder::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::args, &builder::variable_order, &builder::output_order> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryEmptyTag>, C>
{
    urd::key<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryEmptyTag>> index;
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::QueryColumn, C>>> columns;
    urd::Store<urd::sequence<ygg::ColumnLayout>> schema;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"columns", &builder::columns>, urd::field<"schema", &builder::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::columns> {}; }
};

}  // namespace urd

#endif
