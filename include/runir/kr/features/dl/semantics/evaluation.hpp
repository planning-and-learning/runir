// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_DL_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_FEATURES_DL_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/dl/semantics/evaluation.hpp"
#include "runir/kr/features/dl/syntax/feature_view.hpp"
#include "runir/kr/features/semantics/evaluation.hpp"
#include "runir/kr/features/declarations.hpp"

namespace runir::kr::features::dl
{

template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename C, runir::kr::dl::semantics::EvaluationContextConcept<Kind> Context>
auto evaluate(urd::index_view<ConcreteFeature<FeatureTag>, C> feature, Context& context)
{
    using runir::kr::dl::semantics::evaluate;
    return evaluate<Kind>(feature.feature(), context);
}

}  // namespace runir::kr::features::dl

#endif
