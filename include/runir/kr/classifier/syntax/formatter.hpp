// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_SYNTAX_FORMATTER_HPP_
#define RUNIR_KR_CLASSIFIER_SYNTAX_FORMATTER_HPP_

#include "runir/formatter.hpp"
#include "runir/kr/classifier/declarations.hpp"

#include <fmt/format.h>

// A classifier as its parser reads it: each view (through runir::kr::classifier::Repository) has an fmt::formatter whose format
// is defined in src/kr/classifier/syntax/formatter.cpp.

/// A classifier literal: its feature's symbol, or (not symbol).
template<>
struct fmt::formatter<runir::kr::classifier::ClassifierLiteralView> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::classifier::ClassifierLiteralView& value, fmt::format_context& context) const;
};

/// A classifier clause: (and literals...).
template<>
struct fmt::formatter<runir::kr::classifier::ClassifierClauseView> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::classifier::ClassifierClauseView& value, fmt::format_context& context) const;
};

/// A classifier: (:classifier (:symbol s) (:features ...) (:expression (or clauses...))), one section per line, indented by 4 spaces per level.
template<>
struct fmt::formatter<runir::kr::classifier::ClassifierView> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::classifier::ClassifierView& value, fmt::format_context& context) const;
};

#endif
