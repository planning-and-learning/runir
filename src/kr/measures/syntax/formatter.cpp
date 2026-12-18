// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/measures/syntax/measure_view.hpp"

#include "runir/kr/measures/inputs/syntax/input_view.hpp"
#include "runir/kr/measures/outputs/syntax/feature_view.hpp"
#include "runir/kr/measures/syntax/repository.hpp"
#include "runir/kr/features/syntax/formatter.hpp"
#include "runir/kr/features/syntax/repository.hpp"

#include <fmt/format.h>
#include <string_view>
#include <utility>
#include <variant>

template<runir::kr::measures::MeasureTag Tag>
fmt::format_context::iterator fmt::formatter<runir::kr::measures::MeasureView<Tag>>::format(const runir::kr::measures::MeasureView<Tag>& value,
                                                                                                 fmt::format_context& context) const
{
    if constexpr (std::same_as<Tag, runir::kr::measures::MinTag>)
        return fmt::format_to(context.out(), "({} x{} {})", Tag::keyword, value.column() + 1, value.operand());
    else
        return fmt::format_to(context.out(), "({} {})", Tag::keyword, value.operand());
}

fmt::format_context::iterator fmt::formatter<runir::kr::measures::inputs::InputView>::format(const runir::kr::measures::inputs::InputView& value,
                                                                                                 fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::pair { value.feature(), runir::kr::features::ExpressionFormatting {} }); }

template<runir::kr::measures::outputs::OutputCategory Category>
fmt::format_context::iterator fmt::formatter<runir::kr::measures::outputs::ConcreteFeatureView<Category>>::format(const runir::kr::measures::outputs::ConcreteFeatureView<Category>& value,
                                                                                                 fmt::format_context& context) const
{ return std::visit([&](auto measure) { return fmt::format_to(context.out(), "{}", measure); }, value.expression()); }

// Each record of the measures repository, and the measure features.
template struct fmt::formatter<runir::kr::measures::MeasureView<runir::kr::measures::NonemptyTag>>;
template struct fmt::formatter<runir::kr::measures::MeasureView<runir::kr::measures::CountTag>>;
template struct fmt::formatter<runir::kr::measures::MeasureView<runir::kr::measures::MinTag>>;
template struct fmt::formatter<runir::kr::measures::inputs::InputView>;
template struct fmt::formatter<runir::kr::measures::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>>;
template struct fmt::formatter<runir::kr::measures::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>>;
