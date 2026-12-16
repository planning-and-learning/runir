// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_ADAPTORS_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_PROPOSITIONAL_ADAPTORS_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/propositional/adaptors/syntax/feature_data.hpp"
#include "runir/kr/propositional/syntax/view.hpp"

#include <concepts>
#include <cstddef>
#include <urd/elements/view.hpp>
#include <variant>

namespace runir::kr::propositional::adaptors
{
/// The syntactic complexity of a propositional feature (defined below), declared before its view, whose functions()
/// list it.
template<PropositionalCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view);
}  // namespace runir::kr::propositional::adaptors

namespace urd
{

template<runir::kr::propositional::adaptors::PropositionalCategory Category, typename V>
struct view_mixin<runir::kr::propositional::adaptors::ConcreteFeature<Category>, V>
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
            return urd::Functions<urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::propositional::adaptors::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

}  // namespace urd

namespace runir::kr::propositional::adaptors
{

/// Calls visit(feature) with the feature bound to each input of a proposition.
template<typename Expression, typename Visit>
void for_each_input_feature(Expression expression, Visit&& visit)
{
    using Record = urd::view_kind_t<Expression>;
    if constexpr (std::same_as<Record, runir::kr::propositional::Input>)
        visit(expression.feature());
    else if constexpr (std::same_as<Record, runir::kr::propositional::Not>)
        std::visit([&](auto operand) { for_each_input_feature(operand, visit); }, expression.operand());
    else if constexpr (std::same_as<Record, runir::kr::propositional::BinaryOperator<runir::kr::propositional::LogicalOperatorKind>>
                       || std::same_as<Record, runir::kr::propositional::BinaryOperator<runir::kr::propositional::ComparisonOperatorKind>>)
    {
        std::visit([&](auto operand) { for_each_input_feature(operand, visit); }, expression.left_operand());
        std::visit([&](auto operand) { for_each_input_feature(operand, visit); }, expression.right_operand());
    }
}

/// Calls visit(feature) with the feature bound to each input of its expression.
template<PropositionalCategory Category, typename C, typename Visit>
void for_each_bound_feature(urd::index_view<ConcreteFeature<Category>, C> feature, Visit&& visit)
{ std::visit([&](auto expression) { for_each_input_feature(expression, visit); }, feature.expression()); }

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

/// The syntactic complexity of a propositional feature: its expression's.
template<PropositionalCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view)
{ return std::visit([&](auto expression) { return expression_complexity(expression); }, view.expression()); }

}  // namespace runir::kr::propositional::adaptors

#endif
