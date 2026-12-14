// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DETAIL_RULE_EVALUATION_CONTROL_HPP_
#define RUNIR_KR_POLICY_DETAIL_RULE_EVALUATION_CONTROL_HPP_

#include "runir/kr/policy/compatibility.hpp"
#include "runir/kr/policy/detail/execution_step.hpp"
#include "runir/kr/policy/detail/rule_evaluation/context.hpp"
#include "runir/kr/policy/rule_evaluator_concepts.hpp"

#include <concepts>
#include <utility>

namespace runir::kr::policy::detail
{

/// A Control rule: a memory move without a planning step.
template<tyr::TaskKind Kind>
class ControlRuleEvaluator
{
    RuleView<ControlTag> m_rule;
    RuleVariantView m_variant;

public:
    using RuleTag = ControlTag;

    ControlRuleEvaluator(RuleView<ControlTag> rule, RuleVariantView variant) : m_rule(rule), m_variant(variant) {}

    [[nodiscard]] auto rule() const noexcept { return m_rule; }

    [[nodiscard]] auto get_variant() const noexcept { return m_variant; }

    /// Emit its memory move where its conditions hold: the same planning state, registers and arguments.
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             policy::EmitConcept<policy::ProgramStep<Kind, StorageStoredState<Storage>>> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool
    emit(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Emit& emit, const Stop& stop) const
    {
        if (!policy::rule_is_applicable(m_rule, state, context.planning_state, *context.environment))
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
                                                                        urd::interned_view(activation.histories()),
                                                                        call_stack(state));
                                      });
        return emit(detail::applied<Kind, Storage>(std::move(target), m_variant, *context.task_context));
    }
};

}  // namespace runir::kr::policy::detail

#endif
