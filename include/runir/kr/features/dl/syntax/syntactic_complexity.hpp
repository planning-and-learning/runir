// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_DL_SYNTAX_SYNTACTIC_COMPLEXITY_HPP_
#define RUNIR_KR_FEATURES_DL_SYNTAX_SYNTACTIC_COMPLEXITY_HPP_

#include "runir/kr/dl/semantics/syntactic_complexity.hpp"
#include "runir/kr/features/dl/syntax/feature_view.hpp"

#include <cstddef>
#include <urd/elements/flat_containers.hpp>

namespace runir::kr::features::dl
{

/// A DL feature's complexity: its DL expression's.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<FeatureTag>, C>& view)
{ return runir::kr::dl::semantics::syntactic_complexity(view.feature()); }

}  // namespace runir::kr::features::dl

#endif
