// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_TRANSITION_EVALUATION_CONTEXT_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_TRANSITION_EVALUATION_CONTEXT_HPP_

#include "runir/kr/dl/semantics/evaluation_context.hpp"
#include "runir/kr/dl/semantics/register_values_view_concepts.hpp"
#include "runir/kr/dl/semantics/state_evaluation_context.hpp"
#include "runir/kr/policy/declarations.hpp"

#include <concepts>
#include <utility>

namespace runir::kr::policy
{

/// Keep source results alive while a candidate's target results are evaluated.
template<typename SourceContext, typename TargetContext>
class EvaluationTransitionContext
{
    SourceContext m_source;
    TargetContext m_target;

public:
    EvaluationTransitionContext(SourceContext source, TargetContext target) : m_source(std::move(source)), m_target(std::move(target)) {}

    auto& source_context() noexcept { return m_source; }

    auto& target_context() noexcept { return m_target; }
};

template<tyr::TaskKind Kind, runir::kr::dl::semantics::EvaluationContextConcept<Kind> SourceContext, runir::kr::dl::semantics::EvaluationContextConcept<Kind> TargetContext>
auto make_evaluation_transition_context(SourceContext source, TargetContext target)
{ return EvaluationTransitionContext<SourceContext, TargetContext>(std::move(source), std::move(target)); }

}  // namespace runir::kr::policy

namespace runir::kr::policy
{

template<typename Context, typename Kind>
concept TransitionEvaluationContextConcept = tyr::TaskKind<Kind> && requires(Context& context) {
    { context.source_context() } -> runir::kr::dl::semantics::EvaluationContextConcept<Kind>;
    { context.target_context() } -> runir::kr::dl::semantics::EvaluationContextConcept<Kind>;
};

template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> S, runir::kr::dl::semantics::RegisterValuesViewConcept R>
class TransitionEvaluationContext
{
private:
    using DlContext = runir::kr::dl::semantics::StateEvaluationContext<Kind, S>;

    DlContext m_source_context;
    DlContext m_target_context;

public:
    TransitionEvaluationContext(const S& source_state,
                                const S& target_state,
                                runir::kr::dl::semantics::Builder& dl_builder,
                                runir::kr::dl::semantics::EvaluationStorage& source,
                                runir::kr::dl::semantics::EvaluationStorage& target) :
        m_source_context(source_state, dl_builder, source),  //
        m_target_context(target_state, dl_builder, target)
    {
    }

    TransitionEvaluationContext(S source_state,
                                S target_state,
                                runir::kr::dl::semantics::Builder& dl_builder,
                                runir::kr::dl::semantics::EvaluationStorage& source,
                                runir::kr::dl::semantics::EvaluationStorage& target,
                                runir::kr::dl::semantics::CallArgumentsView arguments,
                                R source_registers,
                                R target_registers) :
        m_source_context(std::move(source_state), dl_builder, source, arguments, source_registers),
        m_target_context(std::move(target_state), dl_builder, target, arguments, target_registers)
    {
    }

    [[nodiscard]] const auto& source_state() const noexcept { return m_source_context.state(); }

    [[nodiscard]] const auto& target_state() const noexcept { return m_target_context.state(); }

    auto& source_context() noexcept { return m_source_context; }

    auto& target_context() noexcept { return m_target_context; }
};

}  // namespace runir::kr::policy

#endif
