// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_EVALUATION_HPP_
#define RUNIR_KR_PS_EVALUATION_HPP_

#include "runir/kr/dl/semantics/evaluation_context.hpp"
#include "runir/kr/ps/family_traits.hpp"
#include "runir/kr/ps/feature_view.hpp"

#include <urd/elements/flat_containers.hpp>

namespace runir::kr::ps
{

template<tyr::TaskKind Kind,
         runir::kr::FamilyTag Family,
         runir::kr::ps::dl::FeatureTag FeatureTag,
         typename C,
         runir::kr::dl::semantics::EvaluationContextConcept<Kind> Context>
auto evaluate(urd::index_view<Feature<Family, FeatureTag>, C> feature, Context& context)
{
    return std::visit([&](auto child) { return evaluate<Kind>(child, context); }, feature.variant());
}

}  // namespace runir::kr::ps

#endif
