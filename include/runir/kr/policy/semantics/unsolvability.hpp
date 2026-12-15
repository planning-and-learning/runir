// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_UNSOLVABILITY_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_UNSOLVABILITY_HPP_

#include "runir/kr/dl/semantics/evaluation_policy.hpp"
#include "runir/kr/dl/semantics/evaluation_storage.hpp"
#include "runir/kr/task_context.hpp"
#include "runir/kr/classifier/semantics/classify.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <concepts>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::policy
{

/// A dead-end detector: `u.is_unsolvable(state)` yields whether the planning state is provably unsolvable.
template<typename U, typename Kind>
concept UnsolvabilityConcept = tyr::TaskKind<Kind> && requires(U& u, const tyr::planning::SharedStateBuilderView<Kind>& state) {
    { u.is_unsolvable(state) } -> std::same_as<bool>;
};

template<tyr::TaskKind Kind>
struct NoUnsolvability
{
    template<tyr::planning::StateBuilderViewConcept<Kind> State>
    [[nodiscard]] bool is_unsolvable(const State&) const noexcept
    { return false; }
};

template<tyr::TaskKind Kind, runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> Policy = runir::kr::dl::semantics::DeltaEvaluationPolicy<Kind>>
class ClassifierUnsolvability
{
private:
    runir::kr::TaskContext<Kind>* m_task_context;
    runir::kr::classifier::ClassifierView m_classifier;
    runir::kr::dl::semantics::EvaluationStorage m_storage;
    Policy m_policy;

public:
    ClassifierUnsolvability(runir::kr::TaskContext<Kind>& task_context, runir::kr::classifier::ClassifierView classifier) :
        m_task_context(&task_context),
        m_classifier(classifier),
        m_storage(*task_context.dl_denotation_repository),
        m_policy(*task_context.search_context->task,
                 [&]
                 {
                     auto roots = urd::Store<urd::sequence<runir::kr::dl::semantics::incremental::EvaluationRoot>> {};
                     for (const auto feature : classifier.features())
                         roots.emplace_back(std::visit([](auto concrete) { return concrete.feature(); }, feature.variant()));
                     return roots;
                 }())
    {
    }

    template<tyr::planning::StateBuilderViewConcept<Kind> State>
    bool is_unsolvable(const State& state)
    {
        m_storage.reset_dynamic();
        m_policy.reset_source();
        auto context =
            m_policy.make_source_context(runir::kr::dl::semantics::StateEvaluationContext<Kind, State>(state, m_task_context->dl_builder, m_storage));
        return runir::kr::classifier::classify<Kind>(m_classifier, context);
    }
};

}  // namespace runir::kr::policy

#endif
