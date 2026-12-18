// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/declarations_instantiations.hpp"
#include "runir/kr/relational/semantics/plan_data.hpp"
#include "runir/kr/relational/syntax/query.hpp"
#include "runir/kr/relational/syntax/query_builder.hpp"
#include "runir/kr/relational/syntax/query_construction.hpp"
#include "runir/kr/relational/syntax/repository.hpp"

#include <urd/out_of_line_instantiations.hpp>

namespace runir::kr::relational
{
namespace
{
template<typename OutputIt>
OutputIt format_query_plan(OutputIt out, const QueryPlan& plan)
{
    // Plain values, so explanations do not depend on the optional public formatters.
    const auto value = [](auto index) { return index.value; };
    for (size_t id = 0; id < plan.node_count(); ++id)
        std::visit(
            [&]<typename Tag>(QueryView<Tag> operation)
            {
                urd::Store<urd::sequence<ygg::uint_t>> children;
                for_each_child(operation, [&](QueryView<> child) { children.push_back(child.index().value); });
                const auto columns =
                    operation.columns()
                    | std::views::transform([](const ygg::ColumnLayout& column) { return fmt::format("{}:{}", column.label.value, column.type); });
                out = fmt::format_to(out, "{}: {}({}) columns=[{}]", id, Tag::operation, fmt::join(children, ","), fmt::join(columns, ","));
                if constexpr (std::same_as<Tag, QueryInputTag>)
                    out = fmt::format_to(out, " slot={}", operation.input_slot());
                if constexpr (std::same_as<Tag, QueryGenericJoinTag>)
                    out = fmt::format_to(out, " variables=[{}]", fmt::join(operation.variable_order() | std::views::transform(value), ","));
                out = fmt::format_to(out, "\n");
            },
            plan[urd::index<Query<>>(ygg::to_uint_t(id))].variant());
    return fmt::format_to(out, "roots=[{}]\n", fmt::join(plan.roots() | std::views::transform(value), ","));
}
}  // namespace

std::string explain(const QueryPlan& plan)
{
    fmt::memory_buffer out;
    format_query_plan(std::back_inserter(out), plan);
    return fmt::to_string(out);
}
}

#if YGG_ENABLE_FMT_FORMATTERS
fmt::format_context::iterator fmt::formatter<runir::kr::relational::QueryPlan>::format(const runir::kr::relational::QueryPlan& plan,
                                                                                       fmt::format_context& ctx) const
{ return runir::kr::relational::format_query_plan(ctx.out(), plan); }

fmt::format_context::iterator fmt::formatter<runir::kr::relational::ColumnSlice>::format(runir::kr::relational::ColumnSlice slice,
                                                                                         fmt::format_context& ctx) const
{ return fmt::format_to(ctx.out(), "{}", slice.value); }
#endif

// The writers of runir::kr::relational::Repository's builders and their views, and the comparisons and hashes of the builders
// (urd::out_of_line: runir/kr/relational/declarations.hpp).
URD_OUT_OF_LINE(runir::kr::relational::Repository, 13)
