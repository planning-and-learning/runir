// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_NOT_VIEW_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_NOT_VIEW_HPP_

#include "runir/kr/propositional/inputs/syntax/input_view.hpp"
#include "runir/kr/propositional/syntax/not_data.hpp"

#include <fmt/base.h>
#include <urd/elements/view.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{

template<typename V>
struct view_mixin<runir::kr::propositional::Not, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto operand() const noexcept { return self().template member<&urd::record_of<V>::operand>(); }

    /// Whether it is constant for a fixed task (stored: prepare_for_insert).
    [[nodiscard]] bool is_static() const noexcept { return self().template member<&urd::record_of<V>::is_static>(); }
};

}  // namespace urd

/// (b_not A).
template<>
struct fmt::formatter<runir::kr::propositional::NotView> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::propositional::NotView& value, fmt::format_context& context) const;
};

#endif
