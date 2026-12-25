// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_CONSTANT_VIEW_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_CONSTANT_VIEW_HPP_

#include "runir/kr/propositional/inputs/syntax/input_view.hpp"
#include "runir/kr/propositional/syntax/constant_data.hpp"

#include <fmt/base.h>
#include <urd/elements/view.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{

template<typename V>
struct view_mixin<runir::kr::propositional::Constant, V>
{
    auto value() const noexcept { return member<&record_of<V>::value>(*this); }

    /// Whether it is constant for a fixed task (stored: prepare_for_insert).
    [[nodiscard]] bool is_static() const noexcept { return member<&record_of<V>::is_static>(*this); }
};

}  // namespace urd

/// (b_const true).
template<>
struct fmt::formatter<runir::kr::propositional::ConstantView> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::propositional::ConstantView& value, fmt::format_context& context) const;
};

#endif
