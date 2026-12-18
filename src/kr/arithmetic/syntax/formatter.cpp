// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/arithmetic/syntax/constant_view.hpp"
#include "runir/kr/arithmetic/syntax/binary_operator_view.hpp"

#include "runir/kr/arithmetic/outputs/syntax/feature_view.hpp"
#include "runir/kr/arithmetic/syntax/repository.hpp"
#include "runir/kr/features/syntax/formatter.hpp"
#include "runir/kr/features/syntax/repository.hpp"

#include <fmt/format.h>
#include <string_view>
#include <utility>
#include <variant>

fmt::format_context::iterator fmt::formatter<runir::kr::arithmetic::ConstantView>::format(const runir::kr::arithmetic::ConstantView& value,
                                                                                                 fmt::format_context& context) const
{ return fmt::format_to(context.out(), "({} {})", runir::kr::arithmetic::NumericalConstantTag::keyword, value.value()); }

template<typename O>
fmt::format_context::iterator fmt::formatter<runir::kr::arithmetic::BinaryOperatorView<O>>::format(const runir::kr::arithmetic::BinaryOperatorView<O>& value,
                                                                                                 fmt::format_context& context) const
{ return std::visit([&](auto left, auto right) { return fmt::format_to(context.out(), "({} {} {})", runir::kr::arithmetic::keyword(value.operation()), left, right); },
                      value.left_operand(),
                      value.right_operand()); }

fmt::format_context::iterator fmt::formatter<runir::kr::arithmetic::inputs::InputView>::format(const runir::kr::arithmetic::inputs::InputView& value,
                                                                                                 fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::pair { value.feature(), runir::kr::features::ExpressionFormatting {} }); }

template<runir::kr::arithmetic::outputs::OutputCategory Category>
fmt::format_context::iterator fmt::formatter<runir::kr::arithmetic::outputs::ConcreteFeatureView<Category>>::format(const runir::kr::arithmetic::outputs::ConcreteFeatureView<Category>& value,
                                                                                                 fmt::format_context& context) const
{ return std::visit([&](auto expression) { return fmt::format_to(context.out(), "{}", expression); }, value.expression()); }

// Each record of the arithmetic repository, and the arithmetic features.
template struct fmt::formatter<runir::kr::arithmetic::ConstantView>;
template struct fmt::formatter<runir::kr::arithmetic::BinaryOperatorView<runir::kr::arithmetic::ArithmeticOperatorKind>>;
template struct fmt::formatter<runir::kr::arithmetic::BinaryOperatorView<runir::kr::arithmetic::ComparisonOperatorKind>>;
template struct fmt::formatter<runir::kr::arithmetic::inputs::InputView>;
template struct fmt::formatter<runir::kr::arithmetic::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>>;
template struct fmt::formatter<runir::kr::arithmetic::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>>;
