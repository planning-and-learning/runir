// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_BINARY_OPERATOR_BUILDER_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_BINARY_OPERATOR_BUILDER_HPP_

#include "runir/kr/propositional/inputs/syntax/input_builder.hpp"
#include "runir/kr/propositional/syntax/binary_operator_data.hpp"
#include "runir/kr/propositional/syntax/binary_operator_view.hpp"

#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/predicate_builder.hpp>
#include <urd/elements/children.hpp>

namespace urd
{

template<runir::kr::propositional::OperatorKind O, typename C>
struct builder<runir::kr::propositional::BinaryOperator<O>, C>
{
    urd::key<runir::kr::propositional::BinaryOperator<O>> index;
    O operation {};
    urd::child_variant<runir::kr::propositional::ExpressionTypes, C> left_operand;
    urd::child_variant<runir::kr::propositional::ExpressionTypes, C> right_operand;
    bool is_static {};

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operation", &builder::operation>,
                           urd::field<"left_operand", &builder::left_operand>,
                           urd::field<"right_operand", &builder::right_operand>,
                           urd::field<"is_static", &builder::is_static>> {};
    }
};

}  // namespace urd

#endif
