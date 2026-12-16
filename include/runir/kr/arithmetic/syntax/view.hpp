// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_SYNTAX_VIEW_HPP_
#define RUNIR_KR_ARITHMETIC_SYNTAX_VIEW_HPP_

#include "runir/kr/arithmetic/inputs/syntax/input_view.hpp"
#include "runir/kr/arithmetic/syntax/data.hpp"

#include <urd/elements/view.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{

template<typename V>
struct view_mixin<runir::kr::arithmetic::Constant, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto value() const noexcept { return self().template member<&urd::record_of<V>::value>(); }
};

template<runir::kr::arithmetic::OperatorKind O, typename V>
struct view_mixin<runir::kr::arithmetic::BinaryOperator<O>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto operation() const noexcept { return self().template member<&urd::record_of<V>::operation>(); }
    auto left_operand() const noexcept { return self().template member<&urd::record_of<V>::left_operand>(); }
    auto right_operand() const noexcept { return self().template member<&urd::record_of<V>::right_operand>(); }
};

}  // namespace urd

/// (n_const 3).
template<>
struct fmt::formatter<urd::index_view<runir::kr::arithmetic::Constant, runir::kr::arithmetic::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::arithmetic::Constant, runir::kr::arithmetic::Repository>& value, fmt::format_context& context) const;
};

/// An operation or comparison: (n_add A B), (n_lt A B).
template<typename O>
struct fmt::formatter<urd::index_view<runir::kr::arithmetic::BinaryOperator<O>, runir::kr::arithmetic::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::arithmetic::BinaryOperator<O>, runir::kr::arithmetic::Repository>& value, fmt::format_context& context) const;
};

#endif
