// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_INPUTS_SYNTAX_INPUTS_HPP_
#define RUNIR_KR_PROPOSITIONAL_INPUTS_SYNTAX_INPUTS_HPP_

#include "runir/kr/propositional/declarations.hpp"

#include <concepts>
#include <urd/elements/view.hpp>
#include <variant>

namespace runir::kr::propositional::inputs
{

/// Calls visit(input) with each input of a proposition.
template<typename Expression, typename Visit>
void for_each_input(Expression expression, Visit&& visit)
{
    using Record = urd::view_kind_t<Expression>;
    if constexpr (std::same_as<Record, runir::kr::propositional::inputs::Input>)
        visit(expression);
    else if constexpr (std::same_as<Record, runir::kr::propositional::Not>)
        std::visit([&](auto operand) { for_each_input(operand, visit); }, expression.operand());
    else if constexpr (std::same_as<Record, runir::kr::propositional::BinaryOperator<runir::kr::propositional::LogicalOperatorKind>>
                       || std::same_as<Record, runir::kr::propositional::BinaryOperator<runir::kr::propositional::ComparisonOperatorKind>>)
    {
        std::visit([&](auto operand) { for_each_input(operand, visit); }, expression.left_operand());
        std::visit([&](auto operand) { for_each_input(operand, visit); }, expression.right_operand());
    }
}

}  // namespace runir::kr::propositional::inputs

#endif
