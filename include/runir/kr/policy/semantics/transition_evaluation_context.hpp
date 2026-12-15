// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_TRANSITION_EVALUATION_CONTEXT_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_TRANSITION_EVALUATION_CONTEXT_HPP_

#include "runir/kr/features/semantics/state_evaluation_context.hpp"
#include "runir/kr/policy/declarations.hpp"

#include <concepts>
#include <tyr/planning/declarations.hpp>
#include <utility>

namespace runir::kr::policy
{

/// A transition's evaluation context: the state contexts of its source and its target. The source context's results
/// stay alive while the target's are evaluated.
template<typename Context, typename Kind>
concept TransitionEvaluationContextConcept = tyr::TaskKind<Kind> && requires(Context& context) {
    { context.source_context() } -> runir::kr::features::StateEvaluationContextConcept<Kind>;
    { context.target_context() } -> runir::kr::features::StateEvaluationContextConcept<Kind>;
};

template<tyr::TaskKind Kind,
         runir::kr::features::StateEvaluationContextConcept<Kind> SourceContext,
         runir::kr::features::StateEvaluationContextConcept<Kind> TargetContext>
class TransitionEvaluationContext
{
    SourceContext m_source_context;
    TargetContext m_target_context;

public:
    TransitionEvaluationContext(SourceContext source_context, TargetContext target_context) :
        m_source_context(std::move(source_context)),
        m_target_context(std::move(target_context))
    {
    }

    SourceContext& source_context() noexcept { return m_source_context; }

    TargetContext& target_context() noexcept { return m_target_context; }
};

template<tyr::TaskKind Kind,
         runir::kr::features::StateEvaluationContextConcept<Kind> SourceContext,
         runir::kr::features::StateEvaluationContextConcept<Kind> TargetContext>
TransitionEvaluationContext<Kind, SourceContext, TargetContext> make_transition_evaluation_context(SourceContext source_context, TargetContext target_context)
{ return TransitionEvaluationContext<Kind, SourceContext, TargetContext>(std::move(source_context), std::move(target_context)); }

}  // namespace runir::kr::policy

#endif
