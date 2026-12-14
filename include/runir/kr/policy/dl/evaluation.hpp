// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DL_EVALUATION_HPP_
#define RUNIR_KR_POLICY_DL_EVALUATION_HPP_

#include "runir/kr/dl/semantics/evaluation.hpp"
#include "runir/kr/policy/dl/feature_view.hpp"
#include "runir/kr/policy/evaluation.hpp"
#include "runir/kr/policy/declarations.hpp"

namespace runir::kr::policy
{

template<tyr::TaskKind Kind, runir::kr::policy::dl::FeatureTag FeatureTag, typename C, runir::kr::dl::semantics::EvaluationContextConcept<Kind> Context>
auto evaluate(urd::index_view<ConcreteFeature<FeatureTag>, C> feature, Context& context)
{
    using runir::kr::dl::semantics::evaluate;
    return evaluate<Kind>(feature.feature(), context);
}

}  // namespace runir::kr::policy

#endif
