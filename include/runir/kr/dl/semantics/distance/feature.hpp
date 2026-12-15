// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_DISTANCE_FEATURE_HPP_
#define RUNIR_KR_DL_SEMANTICS_DISTANCE_FEATURE_HPP_

#include "runir/kr/dl/semantics/heuristics/projection.hpp"
#include "runir/kr/dl/translations/ygg_query.hpp"

#include <optional>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::dl::semantics
{

/// The edges of one n_distance: the input slots of its translated edge query and a yggdrasil min-distance evaluator
/// over them (runir::kr::relational::MinDistance in full evaluation, runir::kr::relational::incremental::MinDistance in incremental
/// evaluation), and for k > 1 query edges the abstraction its pattern database heuristic is built from.
template<typename Distance>
struct DistanceFeature
{
    urd::Store<urd::sequence<QuerySlot>> slots;
    Distance distance;
    std::optional<heuristics::EdgeAbstraction> abstraction;
};

}  // namespace runir::kr::dl::semantics

#endif
