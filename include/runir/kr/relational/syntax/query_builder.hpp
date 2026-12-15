// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_SYNTAX_QUERY_BUILDER_HPP_
#define RUNIR_KR_RELATIONAL_SYNTAX_QUERY_BUILDER_HPP_

#include "runir/kr/relational/syntax/query_data.hpp"
#include "runir/kr/relational/syntax/query_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <variant>

namespace urd
{

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::Query<>, C>
{
    urd::key<runir::kr::relational::Query<>> index;
    urd::child_variant<boost::mp11::mp_transform<runir::kr::relational::Query, runir::kr::relational::QueryConstructorTags>, C> variant;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"variant", &builder::variant>> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::Query<runir::kr::relational::QueryInputTag>, C>
{
    urd::key<runir::kr::relational::Query<runir::kr::relational::QueryInputTag>> index;
    size_t input_slot {};
    urd::Store<urd::sequence<ygg::ColumnLayout>> columns;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"input_slot", &builder::input_slot>, urd::field<"columns", &builder::columns>> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::Query<runir::kr::relational::QueryEmptyTag>, C>
{
    urd::key<runir::kr::relational::Query<runir::kr::relational::QueryEmptyTag>> index;
    urd::Store<urd::sequence<ygg::ColumnLayout>> columns;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"columns", &builder::columns>> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename Tag, typename C>
    requires boost::mp11::mp_set_contains<runir::kr::relational::QueryJoinTags, Tag>::value
struct builder<runir::kr::relational::Query<Tag>, C>
{
    urd::key<runir::kr::relational::Query<Tag>> index;
    urd::child<runir::kr::relational::Query<>, C> left_operand;
    urd::child<runir::kr::relational::Query<>, C> right_operand;
    urd::data<runir::kr::relational::JoinPlan> plan;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"left_operand", &builder::left_operand>,
                           urd::field<"right_operand", &builder::right_operand>,
                           urd::field<"plan", &builder::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::left_operand, &builder::right_operand> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename Tag, typename C>
    requires boost::mp11::mp_set_contains<runir::kr::relational::QuerySetTags, Tag>::value
struct builder<runir::kr::relational::Query<Tag>, C>
{
    urd::key<runir::kr::relational::Query<Tag>> index;
    urd::child<runir::kr::relational::Query<>, C> left_operand;
    urd::child<runir::kr::relational::Query<>, C> right_operand;
    urd::data<runir::kr::relational::SetPlan> plan;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"left_operand", &builder::left_operand>,
                           urd::field<"right_operand", &builder::right_operand>,
                           urd::field<"plan", &builder::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::left_operand, &builder::right_operand> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::Query<runir::kr::relational::QueryProjectTag>, C>
{
    urd::key<runir::kr::relational::Query<runir::kr::relational::QueryProjectTag>> index;
    urd::child<runir::kr::relational::Query<>, C> operand;
    urd::Store<urd::sequence<urd::key<ygg::Column>>> labels;
    urd::data<runir::kr::relational::ProjectionPlan> plan;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &builder::operand>, urd::field<"labels", &builder::labels>, urd::field<"plan", &builder::plan>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::operand, &builder::labels> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::Query<runir::kr::relational::QueryRenameTag>, C>
{
    urd::key<runir::kr::relational::Query<runir::kr::relational::QueryRenameTag>> index;
    urd::child<runir::kr::relational::Query<>, C> operand;
    urd::Store<urd::sequence<urd::key<ygg::Column>>> labels;
    urd::Store<urd::sequence<ygg::ColumnLayout>> columns;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &builder::operand>, urd::field<"labels", &builder::labels>, urd::field<"columns", &builder::columns>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::operand, &builder::labels> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::Query<runir::kr::relational::QuerySelectEqualTag>, C>
{
    urd::key<runir::kr::relational::Query<runir::kr::relational::QuerySelectEqualTag>> index;
    urd::child<runir::kr::relational::Query<>, C> operand;
    urd::key<ygg::Column> left_column;
    urd::key<ygg::Column> right_column;
    urd::data<runir::kr::relational::SelectEqualPlan> plan;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operand", &builder::operand>,
                           urd::field<"left_column", &builder::left_column>,
                           urd::field<"right_column", &builder::right_column>,
                           urd::field<"plan", &builder::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::operand, &builder::left_column, &builder::right_column> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::Query<runir::kr::relational::QuerySelectValueTag>, C>
{
    urd::key<runir::kr::relational::Query<runir::kr::relational::QuerySelectValueTag>> index;
    urd::child<runir::kr::relational::Query<>, C> operand;
    urd::key<ygg::Column> column;
    ygg::Value constant {};
    ygg::TypeId constant_type {};
    urd::data<runir::kr::relational::SelectValuePlan> plan;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operand", &builder::operand>,
                           urd::field<"column", &builder::column>,
                           urd::field<"constant", &builder::constant>,
                           urd::field<"constant_type", &builder::constant_type>,
                           urd::field<"plan", &builder::plan>> {};
    }

    static constexpr auto identifying_members() noexcept
    { return urd::Members<&builder::operand, &builder::column, &builder::constant, &builder::constant_type> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::relational::Query<runir::kr::relational::QueryGenericJoinTag>, C>
{
    urd::key<runir::kr::relational::Query<runir::kr::relational::QueryGenericJoinTag>> index;
    urd::Store<urd::sequence<urd::child<runir::kr::relational::Query<>, C>>> inputs;
    urd::Store<urd::sequence<urd::key<ygg::Column>>> variable_order;
    urd::Store<urd::sequence<urd::key<ygg::Column>>> output_order;
    urd::data<runir::kr::relational::GenericJoinPlan> plan;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"inputs", &builder::inputs>,
                           urd::field<"variable_order", &builder::variable_order>,
                           urd::field<"output_order", &builder::output_order>,
                           urd::field<"plan", &builder::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::inputs, &builder::variable_order, &builder::output_order> {}; }
};

}  // namespace urd

#endif
