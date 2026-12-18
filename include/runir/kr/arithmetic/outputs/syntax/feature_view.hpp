// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_ARITHMETIC_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/arithmetic/inputs/syntax/inputs.hpp"
#include "runir/kr/arithmetic/outputs/syntax/feature_data.hpp"
#include "runir/kr/arithmetic/syntax/constant_view.hpp"
#include "runir/kr/arithmetic/syntax/binary_operator_view.hpp"

#include <concepts>
#include <cstddef>
#include <urd/elements/view.hpp>
#include <variant>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::arithmetic::outputs
{
/// The syntactic complexity of an arithmetic feature (defined below), declared before its view, whose functions()
/// list it.
template<OutputCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view);
}  // namespace runir::kr::arithmetic::outputs

namespace urd
{

template<runir::kr::arithmetic::outputs::OutputCategory Category, typename V>
struct view_mixin<runir::kr::arithmetic::outputs::ConcreteFeature<Category>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// Its expression: a constant, an operation or a comparison.
    auto expression() const noexcept { return self().template member<&urd::record_of<V>::expression>(); }

    static constexpr auto functions() noexcept
    {
        // syntactic_complexity() where it is defined: a stored view's (index_view).
        if constexpr (urd::Indexed<V>)
            return urd::Functions<urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::arithmetic::outputs::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

}  // namespace urd

namespace runir::kr::arithmetic::outputs
{

/// Calls visit(input) with each input its expression reads.
template<OutputCategory Category, typename C, typename Visit>
void for_each_input(urd::index_view<ConcreteFeature<Category>, C> feature, Visit&& visit)
{ std::visit([&](auto expression) { runir::kr::arithmetic::inputs::for_each_input(expression, visit); }, feature.expression()); }

/// The syntactic complexity of a term or an arithmetic atom: 1 per record, an input 1 too (the feature bound to it is
/// not part of the expression).
template<typename Expression>
std::size_t expression_complexity(Expression expression)
{
    using Record = urd::view_kind_t<Expression>;
    const auto operand_complexity = [&](auto operand) { return std::visit([&](auto view) { return expression_complexity(view); }, operand); };
    if constexpr (std::same_as<Record, runir::kr::arithmetic::inputs::Input> || std::same_as<Record, runir::kr::arithmetic::Constant>)
        return 1;
    else
        return 1 + operand_complexity(expression.left_operand()) + operand_complexity(expression.right_operand());
}

/// Whether an arithmetic feature is static: its expression's (stored on it).
template<OutputCategory Category, typename C>
bool is_static(urd::index_view<ConcreteFeature<Category>, C> feature)
{ return std::visit([](auto expression) { return expression.is_static(); }, feature.expression()); }

/// The syntactic complexity of an arithmetic feature: its expression's.
template<OutputCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view)
{ return std::visit([&](auto expression) { return expression_complexity(expression); }, view.expression()); }

}  // namespace runir::kr::arithmetic::outputs

/// An arithmetic feature: its expression. Defined in src/kr/arithmetic/syntax/formatter.cpp.
template<runir::kr::arithmetic::outputs::OutputCategory Category>
struct fmt::formatter<urd::index_view<runir::kr::arithmetic::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::arithmetic::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value, fmt::format_context& context) const;
};

#endif
