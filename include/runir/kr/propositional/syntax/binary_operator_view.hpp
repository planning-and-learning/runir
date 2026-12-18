// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_BINARY_OPERATOR_VIEW_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_BINARY_OPERATOR_VIEW_HPP_

#include "runir/kr/propositional/inputs/syntax/input_view.hpp"
#include "runir/kr/propositional/syntax/binary_operator_data.hpp"

#include <urd/elements/view.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{

template<runir::kr::propositional::OperatorKind O, typename V>
struct view_mixin<runir::kr::propositional::BinaryOperator<O>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// Whether it is constant for a fixed task (stored: prepare_for_insert).
    [[nodiscard]] bool is_static() const noexcept { return self().template member<&urd::record_of<V>::is_static>(); }
    auto operation() const noexcept { return self().template member<&urd::record_of<V>::operation>(); }
    auto left_operand() const noexcept { return self().template member<&urd::record_of<V>::left_operand>(); }
    auto right_operand() const noexcept { return self().template member<&urd::record_of<V>::right_operand>(); }
};

}  // namespace urd

/// A connective or comparison: (b_and A B), (b_eq A B).
template<typename O>
struct fmt::formatter<urd::index_view<runir::kr::propositional::BinaryOperator<O>, runir::kr::propositional::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::propositional::BinaryOperator<O>, runir::kr::propositional::Repository>& value, fmt::format_context& context) const;
};

#endif
