// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/datalog/declarations.hpp"

#include "runir/kr/datalog/syntax/builder.hpp"
#include "runir/kr/datalog/syntax/construction.hpp"
#include "runir/kr/datalog/declarations_instantiations.hpp"
#include "runir/kr/datalog/syntax/repository.hpp"
#include "runir/kr/datalog/inputs/syntax/input_view.hpp"
#include "runir/kr/datalog/outputs/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/formatter.hpp"
#include "runir/kr/features/syntax/repository.hpp"
#include <utility>

#include <array>
#include <string_view>
#include <urd/out_of_line_instantiations.hpp>

#if YGG_ENABLE_FMT_FORMATTERS
namespace dl = runir::kr::datalog;

fmt::format_context::iterator fmt::formatter<dl::AggregateFunction, char>::format(dl::AggregateFunction function, fmt::format_context& ctx) const
{
    static constexpr auto names = std::array<std::string_view, 4> { "COUNT", "SUM", "MIN", "MAX" };
    return fmt::format_to(ctx.out(), "{}", names[static_cast<size_t>(function)]);
}

fmt::format_context::iterator fmt::formatter<dl::Term, char>::format(const dl::Term& term, fmt::format_context& ctx) const
{ return term.is_variable() ? fmt::format_to(ctx.out(), "?{}", term.value) : fmt::format_to(ctx.out(), "{}", term.value); }

fmt::format_context::iterator fmt::formatter<dl::Comparison, char>::format(const dl::Comparison& comparison, fmt::format_context& ctx) const
{
    static constexpr auto names = std::array<std::string_view, 4> { "=", "!=", "<", "<=" };
    return fmt::format_to(ctx.out(), "{} {} {}", comparison.lhs, names[static_cast<size_t>(comparison.kind)], comparison.rhs);
}

fmt::format_context::iterator fmt::formatter<dl::Arithmetic, char>::format(const dl::Arithmetic& arithmetic, fmt::format_context& ctx) const
{
    static constexpr auto names = std::array<std::string_view, 6> { "+", "-", "*", "/", "min", "max" };
    return fmt::format_to(ctx.out(), "?{} = {} {} {}", arithmetic.result, arithmetic.lhs, names[static_cast<size_t>(arithmetic.operation)], arithmetic.rhs);
}
#endif

// The writers of runir::kr::datalog::Repository's builders and their views, and the comparisons and hashes of the builders
// (urd::out_of_line: runir/kr/datalog/declarations.hpp).
URD_OUT_OF_LINE(runir::kr::datalog::Repository, 6)

fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::datalog::inputs::Input, runir::kr::datalog::Repository>>::format(const urd::index_view<runir::kr::datalog::inputs::Input, runir::kr::datalog::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::pair { value.feature(), runir::kr::features::ExpressionFormatting {} }); }

template<runir::kr::datalog::outputs::OutputCategory Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::datalog::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>>::format(const urd::index_view<runir::kr::datalog::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::string_view(value.relation().name())); }

// The inputs, and the Datalog features.
template struct fmt::formatter<urd::index_view<runir::kr::datalog::inputs::Input, runir::kr::datalog::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::datalog::outputs::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::datalog::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::datalog::outputs::ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>>;
