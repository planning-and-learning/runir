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
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// Whether it is constant for a fixed task (stored: prepare_for_insert).
    [[nodiscard]] bool is_static() const noexcept { return self().template member<&urd::record_of<V>::is_static>(); }
    auto predicate() const noexcept { return self().template member<&urd::record_of<V>::predicate>(); }
    auto polarity() const noexcept { return self().template member<&urd::record_of<V>::polarity>(); }
};

}  // namespace urd

/// The atoms of a predicate in the state or the goal: (q_atomic_state "p"), (q_atomic_goal "p" true). Defined in
/// src/kr/atoms/syntax/formatter.cpp.
template<typename Tag>
struct fmt::formatter<urd::index_view<runir::kr::atoms::Atom<Tag>, runir::kr::atoms::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::atoms::Atom<Tag>, runir::kr::atoms::Repository>& value, fmt::format_context& context) const;
};

#endif
