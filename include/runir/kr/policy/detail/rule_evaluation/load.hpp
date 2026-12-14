// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DETAIL_RULE_EVALUATION_LOAD_HPP_
#define RUNIR_KR_POLICY_DETAIL_RULE_EVALUATION_LOAD_HPP_

#include "runir/kr/policy/dl/evaluation.hpp"
#include "runir/kr/policy/detail/execution_step.hpp"
#include "runir/kr/policy/detail/rule_evaluation/binding.hpp"
#include "runir/kr/policy/detail/rule_evaluation/context.hpp"
#include "runir/kr/policy/rule_evaluator_concepts.hpp"

#include <concepts>
#include <utility>

namespace runir::kr::policy::detail
{

template<tyr::TaskKind Kind, runir::kr::dl::ConceptOrRoleTag Category>
class LoadRuleEvaluator
{
    RuleView<LoadTag<Category>> m_rule;
    RuleVariantView m_variant;

public:
    using RuleTag = LoadTag<Category>;

    LoadRuleEvaluator(RuleView<LoadTag<Category>> rule, RuleVariantView variant) : m_rule(rule), m_variant(variant) {}

    [[nodiscard]] auto rule() const noexcept { return m_rule; }

    [[nodiscard]] auto get_variant() const noexcept { return m_variant; }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             policy::EmitConcept<policy::ProgramStep<Kind, StorageStoredState<Storage>>> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool
    emit(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Emit& emit, const Stop& stop) const
    {
        const auto& planning_state = context.planning_state;
        const auto rule = m_rule;
        const auto rule_variant = m_variant;
        if (!policy::rule_is_applicable(rule, state, planning_state, *context.environment))
            return true;
        auto state_context = context.make_dl_context(state);
        const auto denotation = evaluate<Kind>(rule.feature(), state_context);
        auto registers = (*context.task_context)->dl_builder.template scratch<runir::kr::dl::semantics::RegisterValues>();
        for (const auto value : denotation.views())
        {
            if (stop())
                return false;
            const auto target_registers = urd::visit_view(state.module_state(),
                                                          [&](const auto& activation)
                                                          { return bound_registers<Kind>(rule, activation.registers(), value, *registers, *context.storage); });
            if (!binding_effects_match(rule, state, planning_state, target_registers, *context.environment))
                continue;
            const auto histories = context.binding_histories(state, target_registers);
            if (!histories)
                continue;
            auto target = urd::visit_view(state.module_state(),
                                          [&](const auto& activation)
                                          {
                                              return context.storage->store(planning_state,
                                                                            activation.mod(),
                                                                            rule.target(),
                                                                            target_registers,
                                                                            activation.arguments(),
                                                                            *histories,
                                                                            call_stack(state));
                                          });
            if (!emit(detail::applied<Kind, Storage>(std::move(target), rule_variant, *context.task_context)))
                return false;
        }
        return true;
    }
};

}  // namespace runir::kr::policy::detail

#endif
