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
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::measures::Measure<Tag>, runir::kr::measures::Repository>>::format(const urd::index_view<runir::kr::measures::Measure<Tag>, runir::kr::measures::Repository>& value,
                                                                                                 fmt::format_context& context) const
{
    if constexpr (std::same_as<Tag, runir::kr::measures::MinTag>)
        return fmt::format_to(context.out(), "({} x{} {})", Tag::keyword, value.column() + 1, value.operand());
    else
        return fmt::format_to(context.out(), "({} {})", Tag::keyword, value.operand());
}

fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::measures::inputs::Input, runir::kr::measures::Repository>>::format(const urd::index_view<runir::kr::measures::inputs::Input, runir::kr::measures::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::pair { value.feature(), runir::kr::features::ExpressionFormatting {} }); }

template<runir::kr::measures::outputs::OutputCategory Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::measures::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>>::format(const urd::index_view<runir::kr::measures::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return std::visit([&](auto measure) { return fmt::format_to(context.out(), "{}", measure); }, value.expression()); }

// Each record of the measures repository, and the measure features.
template struct fmt::formatter<urd::index_view<runir::kr::measures::Measure<runir::kr::measures::NonemptyTag>, runir::kr::measures::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::measures::Measure<runir::kr::measures::CountTag>, runir::kr::measures::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::measures::Measure<runir::kr::measures::MinTag>, runir::kr::measures::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::measures::inputs::Input, runir::kr::measures::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::measures::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::measures::outputs::ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>>;
