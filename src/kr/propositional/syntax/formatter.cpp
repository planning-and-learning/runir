// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/features/syntax/formatter.hpp"

#include "runir/kr/features/categories.hpp"
#include "runir/kr/features/syntax/repository.hpp"
#include "runir/kr/propositional/outputs/syntax/feature_view.hpp"
#include "runir/kr/propositional/syntax/binary_operator_view.hpp"
#include "runir/kr/propositional/syntax/constant_view.hpp"
#include "runir/kr/propositional/syntax/not_view.hpp"
#include "runir/kr/propositional/syntax/repository.hpp"

#include <fmt/format.h>
#include <string_view>
#include <utility>
#include <variant>

fmt::format_context::iterator fmt::formatter<runir::kr::propositional::ConstantView>::format(const runir::kr::propositional::ConstantView& value,
                                                                                             fmt::format_context& context) const
{
    return fmt::format_to(context.out(),
                          "({} {})",
                          runir::kr::propositional::BooleanConstantTag::keyword,
                          runir::kr::features::truth_value_keyword(value.value()));
}

fmt::format_context::iterator fmt::formatter<runir::kr::propositional::NotView>::format(const runir::kr::propositional::NotView& value,
                                                                                        fmt::format_context& context) const
{
    return std::visit([&](auto operand) { return fmt::format_to(context.out(), "({} {})", runir::kr::propositional::NotTag::keyword, operand); },
                      value.operand());
}

template<typename O>
fmt::format_context::iterator
fmt::formatter<runir::kr::propositional::BinaryOperatorView<O>>::format(const runir::kr::propositional::BinaryOperatorView<O>& value,
                                                                        fmt::format_context& context) const
{
    return std::visit([&](auto left, auto right)
                      { return fmt::format_to(context.out(), "({} {} {})", runir::kr::propositional::keyword(value.operation()), left, right); },
                      value.left_operand(),
                      value.right_operand());
}

fmt::format_context::iterator fmt::formatter<runir::kr::propositional::inputs::InputView>::format(const runir::kr::propositional::inputs::InputView& value,
                                                                                                  fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::pair { value.feature(), runir::kr::features::ExpressionFormatting {} }); }

template<runir::kr::propositional::outputs::OutputCategory Category>
fmt::format_context::iterator fmt::formatter<runir::kr::propositional::outputs::ConcreteFeatureView<Category>>::format(
    const runir::kr::propositional::outputs::ConcreteFeatureView<Category>& value,
    fmt::format_context& context) const
{
    return std::visit([&](auto expression) { return fmt::format_to(context.out(), "{}", expression); }, value.expression());
}

// Each record of the propositional repository, and the propositional features.
template struct fmt::formatter<runir::kr::propositional::ConstantView>;
template struct fmt::formatter<runir::kr::propositional::NotView>;
template struct fmt::formatter<runir::kr::propositional::BinaryOperatorView<runir::kr::propositional::LogicalOperatorKind>>;
template struct fmt::formatter<runir::kr::propositional::BinaryOperatorView<runir::kr::propositional::ComparisonOperatorKind>>;
template struct fmt::formatter<runir::kr::propositional::inputs::InputView>;
template struct fmt::formatter<runir::kr::propositional::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>>;
