// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_RULE_EVALUATOR_CONCEPTS_HPP_
#define RUNIR_KR_PS_RULE_EVALUATOR_CONCEPTS_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/dl/semantics/evaluation_policy.hpp"
#include "runir/kr/ps/family_traits.hpp"

#include <concepts>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <utility>

namespace runir::kr::ps
{

/// Family specializations borrow execution services and reuse prepared source planning views.
/// Storage is supplied by Ext; Base and ICP use their fixed execution services.
template<FamilyTag Family,
         tyr::TaskKind Kind,
         typename Storage = void,
         tyr::planning::StateBuilderViewConcept<Kind> PlanningState = tyr::planning::SharedStateBuilderView<Kind>,
         runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy = runir::kr::dl::semantics::DefaultEvaluationPolicy<Kind>>
struct RuleEvaluationContext;

/// Consume a result; false requests early termination. The callback may mutate search state.
template<typename Emit, typename Result>
concept EmitConcept = requires(Emit& emit, Result result) {
    { emit(std::move(result)) } -> std::same_as<bool>;
};

/// Poll for cancellation; true requests termination. The callback may change between polls.
template<typename Stop>
concept StopConcept = requires(Stop& stop) {
    { stop() } -> std::same_as<bool>;
};

}  // namespace runir::kr::ps

#endif
