// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_TRANSITION_EVALUATION_CONTEXT_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_TRANSITION_EVALUATION_CONTEXT_HPP_

#include "runir/kr/features/semantics/context.hpp"
#include "runir/kr/policy/declarations.hpp"

#include <concepts>
#include <tyr/planning/declarations.hpp>
#include <utility>

namespace runir::kr::policy
{

template<typename Context, typename Kind>
concept TransitionEvaluationContextConcept = tyr::TaskKind<Kind> && requires(Context& context) {
    { context.source_context() } -> std::same_as<runir::kr::features::Context<Kind>&>;
    { context.target_context() } -> std::same_as<runir::kr::features::Context<Kind>&>;
};

/// A rule's contexts: its source state's, made by the source evaluator, and its target state's, made by the target
/// evaluator (docs/evaluation/joint-evaluation.rst).
template<tyr::TaskKind Kind>
class TransitionEvaluationContext
{
    runir::kr::features::Context<Kind> m_source_context;
    runir::kr::features::Context<Kind> m_target_context;

public:
    TransitionEvaluationContext(runir::kr::features::Context<Kind> source_context, runir::kr::features::Context<Kind> target_context) :
        m_source_context(std::move(source_context)),
        m_target_context(std::move(target_context))
    {
    }

    runir::kr::features::Context<Kind>& source_context() noexcept { return m_source_context; }

    runir::kr::features::Context<Kind>& target_context() noexcept { return m_target_context; }
};

}  // namespace runir::kr::policy

#endif
