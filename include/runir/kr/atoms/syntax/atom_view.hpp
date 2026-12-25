// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ATOMS_SYNTAX_ATOM_VIEW_HPP_
#define RUNIR_KR_ATOMS_SYNTAX_ATOM_VIEW_HPP_

#include "runir/kr/atoms/syntax/atom_data.hpp"

#include <fmt/base.h>
#include <urd/elements/view.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{

template<typename Tag, typename V>
struct view_mixin<runir::kr::atoms::Atom<Tag>, V>
{
    auto predicate() const noexcept { return member<&record_of<V>::predicate>(*this); }

    auto polarity() const noexcept { return member<&record_of<V>::polarity>(*this); }

    /// Whether it is constant for a fixed task (stored: prepare_for_insert).
    [[nodiscard]] bool is_static() const noexcept { return member<&record_of<V>::is_static>(*this); }
};

}  // namespace urd

/// The atoms of a predicate in the state or the goal: (q_atomic_state "p"), (q_atomic_goal "p" true). Defined in
/// src/kr/atoms/syntax/formatter.cpp.
template<typename Tag>
struct fmt::formatter<runir::kr::atoms::AtomView<Tag>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::atoms::AtomView<Tag>& value, fmt::format_context& context) const;
};

#endif
