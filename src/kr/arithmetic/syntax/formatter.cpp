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

fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::arithmetic::Constant, runir::kr::arithmetic::Repository>>::format(const urd::index_view<runir::kr::arithmetic::Constant, runir::kr::arithmetic::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return fmt::format_to(context.out(), "({} {})", runir::kr::arithmetic::NumericalConstantTag::keyword, value.value()); }

template<typename O>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::arithmetic::BinaryOperator<O>, runir::kr::arithmetic::Repository>>::format(const urd::index_view<runir::kr::arithmetic::BinaryOperator<O>, runir::kr::arithmetic::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return std::visit([&](auto left, auto right) { return fmt::format_to(context.out(), "({} {} {})", runir::kr::arithmetic::keyword(value.operation()), left, right); },
                      value.left_operand(),
                      value.right_operand()); }

fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::arithmetic::inputs::Input, runir::kr::arithmetic::Repository>>::format(const urd::index_view<runir::kr::arithmetic::inputs::Input, runir::kr::arithmetic::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::pair { value.feature(), runir::kr::features::ExpressionFormatting {} }); }

template<runir::kr::arithmetic::outputs::OutputCategory Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::arithmetic::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>>::format(const urd::index_view<runir::kr::arithmetic::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return std::visit([&](auto expression) { return fmt::format_to(context.out(), "{}", expression); }, value.expression()); }

// Each record of the arithmetic repository, and the arithmetic features.
template struct fmt::formatter<urd::index_view<runir::kr::arithmetic::Constant, runir::kr::arithmetic::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::arithmetic::BinaryOperator<runir::kr::arithmetic::ArithmeticOperatorKind>, runir::kr::arithmetic::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::arithmetic::BinaryOperator<runir::kr::arithmetic::ComparisonOperatorKind>, runir::kr::arithmetic::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::arithmetic::inputs::Input, runir::kr::arithmetic::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::arithmetic::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::arithmetic::outputs::ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>>;
