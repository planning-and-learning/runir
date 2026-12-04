// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATABASE_SYNTAX_QUERY_BUILDER_HPP_
#define RUNIR_KR_DATABASE_SYNTAX_QUERY_BUILDER_HPP_

#include "runir/kr/database/syntax/query_data.hpp"
#include "runir/kr/database/syntax/query_view.hpp"

#include <optional>
#include <urd/elements/pack.hpp>
#include <urd/elements/children.hpp>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::Query<>, C>
{
    urd::key<runir::kr::database::Query<>> index;
    urd::child_variant<boost::mp11::mp_transform<runir::kr::database::Query, runir::kr::database::QueryConstructorTags>, C> variant;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"variant", &builder::variant>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::variant> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::Query<runir::kr::database::QueryInputTag>, C>
{
    urd::key<runir::kr::database::Query<runir::kr::database::QueryInputTag>> index;
    size_t input_slot = 0;
    std::vector<ygg::ColumnLayout> columns;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"input_slot", &builder::input_slot>, urd::field<"columns", &builder::columns>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::input_slot, &builder::columns> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::Query<runir::kr::database::QueryEmptyTag>, C>
{
    urd::key<runir::kr::database::Query<runir::kr::database::QueryEmptyTag>> index;
    std::vector<ygg::ColumnLayout> columns;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"columns", &builder::columns>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::columns> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename Tag, typename C>
    requires boost::mp11::mp_contains<runir::kr::database::QueryJoinTags, Tag>::value
struct builder<runir::kr::database::Query<Tag>, C>
{
    urd::key<runir::kr::database::Query<Tag>> index;
    urd::child<runir::kr::database::Query<>, C> left_operand;
    urd::child<runir::kr::database::Query<>, C> right_operand;
    urd::data<runir::kr::database::JoinPlan> plan;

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
    requires boost::mp11::mp_contains<runir::kr::database::QuerySetTags, Tag>::value
struct builder<runir::kr::database::Query<Tag>, C>
{
    urd::key<runir::kr::database::Query<Tag>> index;
    urd::child<runir::kr::database::Query<>, C> left_operand;
    urd::child<runir::kr::database::Query<>, C> right_operand;
    urd::data<runir::kr::database::SetPlan> plan;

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
struct builder<runir::kr::database::Query<runir::kr::database::QueryProjectTag>, C>
{
    urd::key<runir::kr::database::Query<runir::kr::database::QueryProjectTag>> index;
    urd::child<runir::kr::database::Query<>, C> operand;
    std::vector<urd::key<ygg::Column>> labels;
    urd::data<runir::kr::database::ProjectionPlan> plan;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &builder::operand>, urd::field<"labels", &builder::labels>, urd::field<"plan", &builder::plan>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::operand, &builder::labels> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::Query<runir::kr::database::QueryRenameTag>, C>
{
    urd::key<runir::kr::database::Query<runir::kr::database::QueryRenameTag>> index;
    urd::child<runir::kr::database::Query<>, C> operand;
    std::vector<urd::key<ygg::Column>> labels;
    std::vector<ygg::ColumnLayout> columns;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &builder::operand>, urd::field<"labels", &builder::labels>, urd::field<"columns", &builder::columns>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::operand, &builder::labels> {}; }
};

/// The builder of Query: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::Query<runir::kr::database::QuerySelectEqualTag>, C>
{
    urd::key<runir::kr::database::Query<runir::kr::database::QuerySelectEqualTag>> index;
    urd::child<runir::kr::database::Query<>, C> operand;
    urd::key<ygg::Column> left_column;
    urd::key<ygg::Column> right_column;
    urd::data<runir::kr::database::SelectEqualPlan> plan;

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
struct builder<runir::kr::database::Query<runir::kr::database::QuerySelectValueTag>, C>
{
    urd::key<runir::kr::database::Query<runir::kr::database::QuerySelectValueTag>> index;
    urd::child<runir::kr::database::Query<>, C> operand;
    urd::key<ygg::Column> column;
    ygg::Value constant = 0;
    ygg::TypeId constant_type {};
    urd::data<runir::kr::database::SelectValuePlan> plan;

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
struct builder<runir::kr::database::Query<runir::kr::database::QueryGenericJoinTag>, C>
{
    urd::key<runir::kr::database::Query<runir::kr::database::QueryGenericJoinTag>> index;
    std::vector<urd::child<runir::kr::database::Query<>, C>> inputs;
    std::vector<urd::key<ygg::Column>> variable_order;
    std::vector<urd::key<ygg::Column>> output_order;
    urd::data<runir::kr::database::GenericJoinPlan> plan;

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
