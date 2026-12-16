// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_VIEW_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_VIEW_HPP_

#include "runir/kr/propositional/syntax/data.hpp"

#include <urd/elements/view.hpp>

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
struct view_mixin<runir::kr::propositional::Input, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// The Boolean feature bound to it, viewed over the features repository (its repository's features()).
    auto feature() const { return self().context().features().view(urd::index<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>>(self().template member<&urd::record_of<V>::feature>().value)); }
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

#endif
