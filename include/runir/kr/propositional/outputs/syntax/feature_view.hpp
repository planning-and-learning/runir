// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_PROPOSITIONAL_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/propositional/inputs/syntax/inputs.hpp"
#include "runir/kr/propositional/outputs/syntax/feature_data.hpp"
#include "runir/kr/propositional/syntax/atom_view.hpp"
#include "runir/kr/propositional/syntax/constant_view.hpp"
#include "runir/kr/propositional/syntax/not_view.hpp"
#include "runir/kr/propositional/syntax/binary_operator_view.hpp"

#include <concepts>
#include <cstddef>
#include <urd/elements/view.hpp>
#include <variant>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::propositional::outputs
{
/// The syntactic complexity of a propositional feature (defined below), declared before its view, whose functions()
/// list it.
template<OutputCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view);
}  // namespace runir::kr::propositional::outputs

namespace urd
{

template<runir::kr::propositional::outputs::OutputCategory Category, typename V>
struct view_mixin<runir::kr::propositional::outputs::ConcreteFeature<Category>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// Its expression: an atom, a constant, a negation, a connective or a comparison.
    auto expression() const noexcept { return self().template member<&urd::record_of<V>::expression>(); }

    static constexpr auto functions() noexcept
    {
        // syntactic_complexity() where it is defined: a stored view's (index_view).
        if constexpr (urd::Indexed<V>)
            return urd::Functions<urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::propositional::outputs::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

}  // namespace urd

namespace runir::kr::propositional::outputs
{

/// Calls visit(input) with each input its expression reads.
template<OutputCategory Category, typename C, typename Visit>
void for_each_input(urd::index_view<ConcreteFeature<Category>, C> feature, Visit&& visit)
{ std::visit([&](auto expression) { runir::kr::propositional::inputs::for_each_input(expression, visit); }, feature.expression()); }

/// The syntactic complexity of a proposition: 1 per record, an input 1 too (the feature bound to it is
/// not part of the expression).
template<typename Expression>
std::size_t expression_complexity(Expression expression)
{
    using Record = urd::view_kind_t<Expression>;
    const auto operand_complexity = [&](auto operand) { return std::visit([&](auto view) { return expression_complexity(view); }, operand); };
    if constexpr (std::same_as<Record, runir::kr::propositional::Not>)
        return 1 + operand_complexity(expression.operand());
    else if constexpr (std::same_as<Record, runir::kr::propositional::BinaryOperator<runir::kr::propositional::LogicalOperatorKind>>
                       || std::same_as<Record, runir::kr::propositional::BinaryOperator<runir::kr::propositional::ComparisonOperatorKind>>)
        return 1 + operand_complexity(expression.left_operand()) + operand_complexity(expression.right_operand());
    else
        return 1;  // a constant, an atom, an input
}

/// Whether a propositional feature is static: its expression's (stored on it).
template<OutputCategory Category, typename C>
bool is_static(urd::index_view<ConcreteFeature<Category>, C> feature)
{ return std::visit([](auto expression) { return expression.is_static(); }, feature.expression()); }

/// The syntactic complexity of a propositional feature: its expression's.
template<OutputCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view)
{ return std::visit([&](auto expression) { return expression_complexity(expression); }, view.expression()); }

}  // namespace runir::kr::propositional::outputs

/// A propositional feature: its expression. Defined in src/kr/propositional/syntax/formatter.cpp.
template<runir::kr::propositional::outputs::OutputCategory Category>
struct fmt::formatter<urd::index_view<runir::kr::propositional::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::propositional::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value, fmt::format_context& context) const;
};

#endif
