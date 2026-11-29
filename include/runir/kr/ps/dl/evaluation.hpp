// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_DL_EVALUATION_HPP_
#define RUNIR_KR_PS_DL_EVALUATION_HPP_

#include "runir/kr/dl/semantics/evaluation.hpp"
#include "runir/kr/ps/dl/feature_view.hpp"
#include "runir/kr/ps/evaluation.hpp"
#include "runir/kr/ps/family_traits.hpp"

namespace runir::kr::ps
{

template<tyr::TaskKind Kind,
         runir::kr::FamilyTag Family,
         runir::kr::ps::dl::FeatureTag FeatureTag,
         typename C,
         runir::kr::dl::semantics::EvaluationContextConcept<Kind> Context>
auto evaluate(urd::index_view<ConcreteFeature<Family, FeatureTag>, C> feature, Context& context)
{
    using runir::kr::dl::semantics::evaluate;
    return evaluate<Kind>(feature.feature(), context);
}

}  // namespace runir::kr::ps

#endif
