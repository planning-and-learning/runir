// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_FORMATTER_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_FORMATTER_HPP_

#include "runir/kr/features/syntax/feature_view.hpp"

#include <fmt/base.h>
#include <urd/elements/view.hpp>
#include <utility>
#include <yggdrasil/formatting/without_format_spec.hpp>

// The alternate form of a feature (its own formatter is declared with its view): defined in
// src/kr/features/syntax/formatter.cpp.

namespace runir::kr::features
{
/// Selects a feature's text as an expression reads it (an input prints so): std::pair { view, ExpressionFormatting {} }.
struct ExpressionFormatting
{
};
}  // namespace runir::kr::features

/// A feature as an expression reads it: a named one by reference, (:relation X), an anonymous one as its concrete feature.
template<runir::kr::features::FeatureTag Category>
struct fmt::formatter<std::pair<urd::index_view<runir::kr::features::Feature<Category>, runir::kr::features::Repository>, runir::kr::features::ExpressionFormatting>> :
    ygg::without_format_spec
{
    fmt::format_context::iterator
    format(const std::pair<urd::index_view<runir::kr::features::Feature<Category>, runir::kr::features::Repository>, runir::kr::features::ExpressionFormatting>& value,
           fmt::format_context& context) const;
};

#endif
