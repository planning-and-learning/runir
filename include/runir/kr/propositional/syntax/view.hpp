// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_VIEW_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_VIEW_HPP_

#include "runir/kr/propositional/inputs/syntax/input_view.hpp"
#include "runir/kr/propositional/syntax/data.hpp"

#include <urd/elements/view.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{

template<typename Tag, typename V>
struct view_mixin<runir::kr::propositional::Atom<Tag>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto predicate() const noexcept { return self().template member<&urd::record_of<V>::predicate>(); }
    auto polarity() const noexcept { return self().template member<&urd::record_of<V>::polarity>(); }
};

template<typename V>
struct view_mixin<runir::kr::propositional::Constant, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto value() const noexcept { return self().template member<&urd::record_of<V>::value>(); }
};

template<typename V>
struct view_mixin<runir::kr::propositional::Not, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto operand() const noexcept { return self().template member<&urd::record_of<V>::operand>(); }
};

template<runir::kr::propositional::OperatorKind O, typename V>
struct view_mixin<runir::kr::propositional::BinaryOperator<O>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto operation() const noexcept { return self().template member<&urd::record_of<V>::operation>(); }
    auto left_operand() const noexcept { return self().template member<&urd::record_of<V>::left_operand>(); }
    auto right_operand() const noexcept { return self().template member<&urd::record_of<V>::right_operand>(); }
};

}  // namespace urd

/// A nullary atom of the state or the goal: (b_atomic_state "p" true).
template<typename Tag>
struct fmt::formatter<urd::index_view<runir::kr::propositional::Atom<Tag>, runir::kr::propositional::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::propositional::Atom<Tag>, runir::kr::propositional::Repository>& value, fmt::format_context& context) const;
};

/// (b_const true).
template<>
struct fmt::formatter<urd::index_view<runir::kr::propositional::Constant, runir::kr::propositional::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::propositional::Constant, runir::kr::propositional::Repository>& value, fmt::format_context& context) const;
};

/// (b_not A).
template<>
struct fmt::formatter<urd::index_view<runir::kr::propositional::Not, runir::kr::propositional::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::propositional::Not, runir::kr::propositional::Repository>& value, fmt::format_context& context) const;
};

/// A connective or comparison: (b_and A B), (b_eq A B).
template<typename O>
struct fmt::formatter<urd::index_view<runir::kr::propositional::BinaryOperator<O>, runir::kr::propositional::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::propositional::BinaryOperator<O>, runir::kr::propositional::Repository>& value, fmt::format_context& context) const;
};

#endif
