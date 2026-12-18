// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_UNSOLVABILITY_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_UNSOLVABILITY_HPP_

#include "runir/kr/classifier/semantics/classify.hpp"
#include "runir/kr/features/semantics/evaluator.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/task_context.hpp"

#include <concepts>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::policy
{

/// A dead-end detector: `u.is_unsolvable(task_context, state)` yields whether the planning state of the task is provably
/// unsolvable.
template<typename U, typename Kind>
concept UnsolvabilityConcept =
    tyr::TaskKind<Kind> && requires(U& u, runir::kr::TaskContext<Kind>& task_context, const tyr::planning::SharedStateBuilderView<Kind>& state) {
        { u.is_unsolvable(task_context, state) } -> std::same_as<bool>;
    };

template<tyr::TaskKind Kind>
struct NoUnsolvability
{
    template<tyr::planning::StateBuilderViewConcept<Kind> State>
    [[nodiscard]] bool is_unsolvable(runir::kr::TaskContext<Kind>&, const State&) const noexcept
    { return false; }
};

template<tyr::TaskKind Kind, runir::kr::features::EvaluationModeTag Mode = runir::kr::features::DeltaEvaluationTag>
class ClassifierUnsolvability
{
private:
    runir::kr::classifier::ClassifierView m_classifier;
    runir::kr::features::Evaluator<Kind, Mode> m_evaluator;

public:
    ClassifierUnsolvability(runir::kr::TaskContext<Kind>& task_context, runir::kr::classifier::ClassifierView classifier) :
        m_classifier(classifier),
        m_evaluator(*task_context.search_context->state_repository, *task_context.value_repository)
    {
    }

    /// The classifier's verdict in a context over the state and an empty scope (one evaluator).
    template<tyr::planning::StateBuilderViewConcept<Kind> State>
    bool is_unsolvable(runir::kr::TaskContext<Kind>& /*task_context*/, const State& state)
    { return runir::kr::classifier::classify<Kind>(m_classifier, m_evaluator.make_context(state)); }
};

}  // namespace runir::kr::policy

#endif
