// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_SYNTAX_BUILDER_HPP_
#define RUNIR_KR_ARITHMETIC_SYNTAX_BUILDER_HPP_

#include "runir/kr/arithmetic/syntax/data.hpp"
#include "runir/kr/arithmetic/syntax/view.hpp"

#include <urd/elements/children.hpp>

namespace urd
{

template<typename C>
struct builder<runir::kr::arithmetic::Constant, C>
{
    urd::key<runir::kr::arithmetic::Constant> index;
    ygg::uint_t value {};

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"value", &builder::value>> {}; }
};

template<typename C>
struct builder<runir::kr::arithmetic::Input, C>
{
    urd::key<runir::kr::arithmetic::Input> index;
    runir::kr::features::InputIdentifier<runir::kr::description_logic::NumericalTag> feature;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &builder::feature>> {}; }
};

template<runir::kr::arithmetic::OperatorKind O, typename C>
struct builder<runir::kr::arithmetic::BinaryOperator<O>, C>
{
    urd::key<runir::kr::arithmetic::BinaryOperator<O>> index;
    O operation {};
    urd::child_variant<runir::kr::arithmetic::NumericalExpressionTypes, C> left_operand;
    urd::child_variant<runir::kr::arithmetic::NumericalExpressionTypes, C> right_operand;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operation", &builder::operation>,
                           urd::field<"left_operand", &builder::left_operand>,
                           urd::field<"right_operand", &builder::right_operand>> {};
    }
};

}  // namespace urd

#endif
