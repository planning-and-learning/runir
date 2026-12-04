// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_EXT_DETAIL_RULE_EVALUATION_SKETCH_HPP_
#define RUNIR_KR_PS_EXT_DETAIL_RULE_EVALUATION_SKETCH_HPP_

#include "runir/datasets/successors.hpp"
#include "runir/kr/ps/ext/compatibility.hpp"
#include "runir/kr/ps/ext/detail/execution_step.hpp"
#include "runir/kr/ps/ext/detail/rule_evaluation/context.hpp"
#include "runir/kr/ps/rule_evaluator_concepts.hpp"

#include <cassert>
#include <concepts>
#include <tyr/planning/environments/deterministic/successors/successor_view.hpp>
#include <tyr/planning/nodes/node_view.hpp>
#include <utility>

namespace runir::kr::ps::ext::detail
{

template<tyr::TaskKind Kind>
class SketchRuleEvaluator
{
    RuleView<SketchTag> m_rule;
    RuleVariantView m_variant;

public:
    using RuleTag = SketchTag;

    SketchRuleEvaluator(RuleView<SketchTag> rule, RuleVariantView variant) : m_rule(rule), m_variant(variant) {}

    [[nodiscard]] auto get_rule() const noexcept { return m_rule; }

    [[nodiscard]] auto get_variant() const noexcept { return m_variant; }

    /// Emit a control-only rule; effectful rules must use matches() on the shared successor batch.
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             EmitConcept<ProgramStep<ExtFamilyTag, Kind, StorageStoredState<Storage>>> Emit,
             StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool
    emit(RuleEvaluationContext<ExtFamilyTag, Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Emit& emit, const Stop& stop) const
    {
        assert(m_rule.effects().empty() && "Effectful Sketch rules require the shared successor batch.");
        if (!ext::rule_is_applicable(m_rule, state, context.planning_state, *context.environment))
            return true;
        if (stop())
            return false;
        auto target = urd::visit_view(state.module_state(),
                                      [&](const auto& activation)
                                      {
                                          return context.storage->store(context.planning_state,
                                                                        activation.mod(),
                                                                        m_rule.target(),
                                                                        activation.registers(),
                                                                        activation.arguments(),
                                                                        call_stack(state));
                                      });
        return emit(detail::applied<Kind, Storage>(std::move(target), m_variant, *context.task_context));
    }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             tyr::planning::StateBuilderViewConcept<Kind> Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool matches(RuleEvaluationContext<ExtFamilyTag, Kind, Storage, PlanningState, EvaluationPolicy>& context,
                 State state,
                 const runir::datasets::LabeledPlanningNode<Kind, Candidate, Binding>& candidate) const
    {
        if (m_rule.effects().empty() || !ext::has_current_source<Kind>(m_rule, state))
            return false;
        auto transition = context.make_dl_transition_context(state, candidate);
        return is_compatible_with<Kind>(m_rule, transition);
    }
};

}  // namespace runir::kr::ps::ext::detail

#endif
