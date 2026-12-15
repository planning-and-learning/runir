// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_FORMATTER_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_FORMATTER_HPP_

#include "runir/formatter.hpp"
#include "runir/kr/features/declarations.hpp"

#include <fmt/format.h>
#include <urd/elements/flat_containers.hpp>

// The features, as the parser reads them: each formatter's format is defined in src/kr/features/syntax/formatter.cpp and
// explicitly instantiated there for the policy repository.

/// A feature: as its concrete feature.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
struct fmt::formatter<urd::index_view<runir::kr::features::Feature<FeatureTag>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::features::Feature<FeatureTag>, C>& value, fmt::format_context& context) const;
};

/// A feature over a DL expression, one section per line: (:boolean (:symbol s) (:expression e)).
template<runir::kr::features::FeatureTag FeatureTag, typename C>
struct fmt::formatter<urd::index_view<runir::kr::features::dl::ConcreteFeature<FeatureTag>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::features::dl::ConcreteFeature<FeatureTag>, C>& value,
                                         fmt::format_context& context) const;
};

#endif
