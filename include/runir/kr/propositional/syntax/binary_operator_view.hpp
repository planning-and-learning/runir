// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_BINARY_OPERATOR_VIEW_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_BINARY_OPERATOR_VIEW_HPP_

#include "runir/kr/propositional/inputs/syntax/input_view.hpp"
#include "runir/kr/propositional/syntax/binary_operator_data.hpp"

#include <fmt/base.h>
#include <urd/elements/view.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{

template<runir::kr::propositional::OperatorKind O, typename V>
struct view_mixin<runir::kr::propositional::BinaryOperator<O>, V>
{
    auto operation() const noexcept { return member<&record_of<V>::operation>(*this); }

    auto left_operand() const noexcept { return member<&record_of<V>::left_operand>(*this); }

    auto right_operand() const noexcept { return member<&record_of<V>::right_operand>(*this); }

    /// Whether it is constant for a fixed task (stored: prepare_for_insert).
    [[nodiscard]] bool is_static() const noexcept { return member<&record_of<V>::is_static>(*this); }
};

}  // namespace urd

/// A connective or comparison: (b_and A B), (b_eq A B).
template<typename O>
struct fmt::formatter<runir::kr::propositional::BinaryOperatorView<O>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::propositional::BinaryOperatorView<O>& value, fmt::format_context& context) const;
};

#endif
