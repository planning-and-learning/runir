// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/propositional/syntax/atom_view.hpp"
#include "runir/kr/propositional/syntax/constant_view.hpp"
#include "runir/kr/propositional/syntax/not_view.hpp"
#include "runir/kr/propositional/syntax/binary_operator_view.hpp"

#include "runir/kr/features/categories.hpp"
#include "runir/kr/features/syntax/formatter.hpp"
#include "runir/kr/features/syntax/repository.hpp"
#include "runir/kr/propositional/outputs/syntax/feature_view.hpp"
#include "runir/kr/propositional/syntax/repository.hpp"

#include <fmt/format.h>
#include <string_view>
#include <utility>
#include <variant>

template<typename Tag>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::propositional::Atom<Tag>, runir::kr::propositional::Repository>>::format(const urd::index_view<runir::kr::propositional::Atom<Tag>, runir::kr::propositional::Repository>& value,
                                                                                                 fmt::format_context& context) const
{
    if constexpr (runir::kr::propositional::is_atomic_state_tag_v<Tag>)
        return fmt::format_to(context.out(), "({} \"{}\")", runir::kr::propositional::AtomicStateSyntaxTag::keyword, std::string_view(value.predicate().name()));
    else
        return fmt::format_to(context.out(),
                              "({} \"{}\" {})",
                              runir::kr::propositional::AtomicGoalSyntaxTag::keyword,
                              std::string_view(value.predicate().name()),
                              runir::kr::features::truth_value_keyword(value.polarity()));
}

fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::propositional::Constant, runir::kr::propositional::Repository>>::format(const urd::index_view<runir::kr::propositional::Constant, runir::kr::propositional::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return fmt::format_to(context.out(), "({} {})", runir::kr::propositional::BooleanConstantTag::keyword, runir::kr::features::truth_value_keyword(value.value())); }

fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::propositional::Not, runir::kr::propositional::Repository>>::format(const urd::index_view<runir::kr::propositional::Not, runir::kr::propositional::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return std::visit([&](auto operand) { return fmt::format_to(context.out(), "({} {})", runir::kr::propositional::NotTag::keyword, operand); }, value.operand()); }

template<typename O>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::propositional::BinaryOperator<O>, runir::kr::propositional::Repository>>::format(const urd::index_view<runir::kr::propositional::BinaryOperator<O>, runir::kr::propositional::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return std::visit([&](auto left, auto right) { return fmt::format_to(context.out(), "({} {} {})", runir::kr::propositional::keyword(value.operation()), left, right); },
                      value.left_operand(),
                      value.right_operand()); }

fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::propositional::inputs::Input, runir::kr::propositional::Repository>>::format(const urd::index_view<runir::kr::propositional::inputs::Input, runir::kr::propositional::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::pair { value.feature(), runir::kr::features::ExpressionFormatting {} }); }

template<runir::kr::propositional::outputs::OutputCategory Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::propositional::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>>::format(const urd::index_view<runir::kr::propositional::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return std::visit([&](auto expression) { return fmt::format_to(context.out(), "{}", expression); }, value.expression()); }

// Each record of the propositional repository, and the propositional features.
template struct fmt::formatter<urd::index_view<runir::kr::propositional::Atom<runir::kr::propositional::AtomicStateTag<tyr::formalism::StaticTag>>, runir::kr::propositional::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::propositional::Atom<runir::kr::propositional::AtomicStateTag<tyr::formalism::FluentTag>>, runir::kr::propositional::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::propositional::Atom<runir::kr::propositional::AtomicStateTag<tyr::formalism::DerivedTag>>, runir::kr::propositional::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::propositional::Atom<runir::kr::propositional::AtomicGoalTag<tyr::formalism::StaticTag>>, runir::kr::propositional::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::propositional::Atom<runir::kr::propositional::AtomicGoalTag<tyr::formalism::FluentTag>>, runir::kr::propositional::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::propositional::Atom<runir::kr::propositional::AtomicGoalTag<tyr::formalism::DerivedTag>>, runir::kr::propositional::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::propositional::Constant, runir::kr::propositional::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::propositional::Not, runir::kr::propositional::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::propositional::BinaryOperator<runir::kr::propositional::LogicalOperatorKind>, runir::kr::propositional::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::propositional::BinaryOperator<runir::kr::propositional::ComparisonOperatorKind>, runir::kr::propositional::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::propositional::inputs::Input, runir::kr::propositional::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::propositional::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>>;
