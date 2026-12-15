// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/features/semantics/state_evaluation_context.hpp"
#include "runir/kr/dl/semantics/evaluation_context.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <urd/elements/flat_containers.hpp>

namespace runir::kr::features
{

template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename C, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
auto evaluate(urd::index_view<Feature<FeatureTag>, C> feature, Context& context)
{
    return std::visit([&](auto child) { return evaluate<Kind>(child, context); }, feature.variant());
}

}  // namespace runir::kr::features

#endif
