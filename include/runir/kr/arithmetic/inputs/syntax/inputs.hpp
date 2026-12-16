// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_INPUTS_SYNTAX_INPUTS_HPP_
#define RUNIR_KR_ARITHMETIC_INPUTS_SYNTAX_INPUTS_HPP_

#include "runir/kr/arithmetic/declarations.hpp"

#include <concepts>
#include <urd/elements/view.hpp>
#include <variant>

namespace runir::kr::arithmetic::inputs
{

/// Calls visit(input) with each input of a term or an arithmetic atom.
template<typename Expression, typename Visit>
void for_each_input(Expression expression, Visit&& visit)
{
    using Record = urd::view_kind_t<Expression>;
    if constexpr (std::same_as<Record, runir::kr::arithmetic::inputs::Input>)
        visit(expression);
    else if constexpr (!std::same_as<Record, runir::kr::arithmetic::Constant>)
    {
        std::visit([&](auto operand) { for_each_input(operand, visit); }, expression.left_operand());
        std::visit([&](auto operand) { for_each_input(operand, visit); }, expression.right_operand());
    }
}

}  // namespace runir::kr::arithmetic::inputs

#endif
