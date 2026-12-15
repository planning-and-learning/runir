// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_SYNTAX_FORMATTER_HPP_
#define RUNIR_KR_RELATIONAL_SYNTAX_FORMATTER_HPP_

#include "runir/formatter.hpp"
#include "runir/kr/relational/syntax/query.hpp"
#include "yggdrasil/formalism/formatter.hpp"
#include "yggdrasil/formatting/formatter.hpp"

#include <fmt/ranges.h>
#include <iterator>
#include <ranges>
#include <string>
#include <urd/format.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::relational
{
/// The plan as text: each node by its number, its operation, children and columns (an input its slot, a generic join its
/// variable order), then its roots.
std::string explain(const QueryPlan& plan);
}  // namespace runir::kr::relational

#if YGG_ENABLE_FMT_FORMATTERS
namespace fmt
{
/// A query plan, as explain writes it.
template<>
struct formatter<runir::kr::relational::QueryPlan, char> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::relational::QueryPlan& plan, fmt::format_context& ctx) const;
};

/// A field's column position: its number.
template<>
struct formatter<runir::kr::relational::ColumnSlice, char> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(runir::kr::relational::ColumnSlice slice, fmt::format_context& ctx) const;
};
}  // namespace fmt
#endif

#endif
