// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_NUMERICAL_BUILDER_HPP_
#define RUNIR_KR_DL_NUMERICAL_BUILDER_HPP_

#include "runir/kr/dl/numerical_data.hpp"

#include <optional>
#include <urd/elements/pack.hpp>
#include <urd/elements/children.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Numerical: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Numerical<F, runir::kr::dl::CountTag>, C>
{
    urd::key<runir::kr::dl::Numerical<F, runir::kr::dl::CountTag>> index;
    runir::kr::dl::argument_child_t<F, C> operand;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &builder::operand>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Numerical: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Numerical<F, runir::kr::dl::ValueTag>, C>
{
    urd::key<runir::kr::dl::Numerical<F, runir::kr::dl::ValueTag>> index;
    urd::child<runir::kr::dl::Query<>, C> operand;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &builder::operand>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Numerical: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Numerical<F, runir::kr::dl::DistanceTag>, C>
{
    urd::key<runir::kr::dl::Numerical<F, runir::kr::dl::DistanceTag>> index;
    runir::kr::dl::vertex_child_t<F, C> sources;
    runir::kr::dl::edge_child_t<F, C> edges;
    runir::kr::dl::vertex_child_t<F, C> targets;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"sources", &builder::sources>, urd::field<"edges", &builder::edges>, urd::field<"targets", &builder::targets>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Numerical: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::dl::Numerical<runir::kr::dl::SemanticFamily, runir::kr::dl::DistanceTag>, C>
{
    urd::key<runir::kr::dl::Numerical<runir::kr::dl::SemanticFamily, runir::kr::dl::DistanceTag>> index;
    runir::kr::dl::vertex_child_t<runir::kr::dl::SemanticFamily, C> sources;
    runir::kr::dl::edge_child_t<runir::kr::dl::SemanticFamily, C> edges;
    runir::kr::dl::vertex_child_t<runir::kr::dl::SemanticFamily, C> targets;
    urd::data<runir::kr::database::DistancePlan> plan {};

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"sources", &builder::sources>,
                           urd::field<"edges", &builder::edges>,
                           urd::field<"targets", &builder::targets>,
                           urd::field<"plan", &builder::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::sources, &builder::edges, &builder::targets> {}; }
};

/// The builder of Numerical: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Numerical<F, runir::kr::dl::ArgumentTag<runir::kr::dl::NumericalTag>>, C>
{
    urd::key<runir::kr::dl::Numerical<F, runir::kr::dl::ArgumentTag<runir::kr::dl::NumericalTag>>> index;
    urd::child<runir::kr::dl::Argument<runir::kr::dl::NumericalTag>, C> argument;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"argument", &builder::argument>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Numerical: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Numerical<F, runir::kr::dl::NumericalConstantTag>, C>
{
    urd::key<runir::kr::dl::Numerical<F, runir::kr::dl::NumericalConstantTag>> index;
    ygg::uint_t value = 0;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"value", &builder::value>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Numerical: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::dl::NumericalBinaryTag Tag, typename C>
struct builder<runir::kr::dl::Numerical<F, Tag>, C>
{
    urd::key<runir::kr::dl::Numerical<F, Tag>> index;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::NumericalTag, C> left_operand;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::NumericalTag, C> right_operand;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"left_operand", &builder::left_operand>, urd::field<"right_operand", &builder::right_operand>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

}  // namespace urd

#endif
