// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_EXT_DETAIL_RULE_EVALUATION_CHOOSE_HPP_
#define RUNIR_KR_PS_EXT_DETAIL_RULE_EVALUATION_CHOOSE_HPP_

#include "runir/kr/ps/dl/evaluation.hpp"
#include "runir/kr/ps/ext/detail/execution_step.hpp"
#include "runir/kr/ps/ext/detail/rule_evaluation/binding.hpp"
#include "runir/kr/ps/ext/detail/rule_evaluation/context.hpp"
#include "runir/kr/ps/rule_evaluator_concepts.hpp"

#include <algorithm>
#include <concepts>
#include <ranges>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>

namespace runir::kr::ps::ext::detail
{

struct ChooseRuleWorkspace
{
    urd::Store<urd::slots<runir::kr::dl::semantics::DenotationElementViewList<runir::kr::dl::ConceptTag>>> concept_bindings;
    urd::Store<urd::slots<runir::kr::dl::semantics::DenotationElementViewList<runir::kr::dl::RoleTag>>> role_bindings;
    urd::Store<urd::sequence<ygg::uint_t>> order_scores;
    urd::Store<urd::sequence<size_t>> order_indices;
};

template<tyr::TaskKind Kind, runir::kr::dl::ConceptOrRoleTag Category>
class ChooseRuleEvaluator
{
    RuleView<ChooseTag<Category>> m_rule;
    RuleVariantView m_variant;

public:
    using RuleTag = ChooseTag<Category>;

    ChooseRuleEvaluator(RuleView<ChooseTag<Category>> rule, RuleVariantView variant) : m_rule(rule), m_variant(variant) {}

    [[nodiscard]] auto get_rule() const noexcept { return m_rule; }

    [[nodiscard]] auto get_variant() const noexcept { return m_variant; }

    /// Resume a retained choice after child search; emit() only enumerates and prepares its alternatives.
    /// Bind a register and move memory while preserving the planning state and caller stack.
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    auto
    choice_step(RuleEvaluationContext<ExtFamilyTag, Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Choice<Category>& choice) const
    {
        if (choice.exhausted())
        {
            auto failure = detail::make_step<Kind, Storage>(ProgramOutcome::FAILURE, context.storage->retain(state), *context.task_context);
            failure.rule = choice.get_rule();
            return failure;
        }
        const auto rule = m_rule;
        auto registers = (*context.task_context)->dl_builder.template scratch<runir::kr::dl::semantics::RegisterValues>();
        auto target =
            urd::visit_view(state.module_state(),
                            [&](const auto& module_)
                            {
                                return context.storage->store(context.planning_state,
                                                              module_.mod(),
                                                              rule.target(),
                                                              bound_registers<Kind>(rule, module_.registers(), choice.current(), *registers, *context.storage),
                                                              module_.arguments(),
                                                              call_stack(state));
                            });
        return detail::applied<Kind, Storage>(std::move(target), choice.get_rule(), *context.task_context);
    }

private:
    template<typename Denotation>
        requires std::ranges::input_range<Denotation>
                 && std::same_as<std::ranges::range_value_t<Denotation>, runir::kr::dl::semantics::DenotationElementView<Category>>
    auto make_choice(ChooseRuleWorkspace& workspace, RuleVariantView rule, Denotation denotation) const
    {
        if constexpr (std::same_as<Category, runir::kr::dl::ConceptTag>)
            return detail::Choice<Category>(rule, denotation, workspace.concept_bindings);
        else
            return detail::Choice<Category>(rule, denotation, workspace.role_bindings);
    }

    /// Ordering is evaluated after binding, and only rearranges the admitted values.
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             EmitConcept<Choice<Category>> Emit,
             StopConcept Stop,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Denotation>
        requires std::ranges::input_range<Denotation>
                 && std::same_as<std::ranges::range_value_t<Denotation>, runir::kr::dl::semantics::DenotationElementView<Category>>
    bool emit_choice(RuleEvaluationContext<ExtFamilyTag, Kind, Storage, PlanningState, EvaluationPolicy>& context,
                     ChooseRuleWorkspace& workspace,
                     RuleView<ChooseTag<Category>> rule,
                     RuleVariantView rule_variant,
                     State state,
                     const PlanningState& planning_state,
                     Denotation denotation,
                     const Emit& emit,
                     const Stop& stop) const
    {
        auto choice = make_choice(workspace, rule_variant, denotation);
        if (stop())
            return false;
        if (!rule.effects().empty())
        {
            auto registers = (*context.task_context)->dl_builder.template scratch<runir::kr::dl::semantics::RegisterValues>();
            auto& bindings = choice.bindings();
            auto admitted = bindings.begin();
            for (const auto& value : bindings)
            {
                if (stop())
                    return false;
                const auto target_registers =
                    urd::visit_view(state.module_state(),
                                    [&](const auto& module_) { return bound_registers<Kind>(rule, module_.registers(), value, *registers, *context.storage); });
                if (binding_effects_match(rule, state, planning_state, target_registers, *context.environment))
                    *admitted++ = value;
            }
            bindings.erase(admitted, bindings.end());
            if (stop())
                return false;
        }
        if (rule.order().empty() || !choice.has_alternatives())
            return emit(std::move(choice));

        // Flat scratch buffers are reused across choices; only ordered values survive in the DFS frame.
        workspace.order_scores.clear();
        workspace.order_indices.clear();
        const auto width = rule.order().size();
        auto registers = (*context.task_context)->dl_builder.template scratch<runir::kr::dl::semantics::RegisterValues>();
        for (const auto& value : choice.bindings())
        {
            if (stop())
                return false;
            const auto target_registers = urd::visit_view(state.module_state(),
                                                          [&](const auto& activation)
                                                          { return bound_registers<Kind>(rule, activation.registers(), value, *registers, *context.storage); });
            context.environment->reset_target();
            auto transition = urd::visit_view(state.module_state(),
                                              [&](const auto& activation)
                                              {
                                                  return context.environment->make_dl_transition_context(planning_state,
                                                                                                         planning_state,
                                                                                                         activation.arguments(),
                                                                                                         activation.registers(),
                                                                                                         target_registers);
                                              });
            for (auto term : rule.order())
            {
                if (stop())
                    return false;
                workspace.order_scores.push_back(
                    std::visit([&](auto feature) { return ygg::uint_t(evaluate<Kind>(feature, transition.get_target_context()).value()); }, term.feature()));
            }
            workspace.order_indices.push_back(workspace.order_indices.size());
        }
        if (stop())
            return false;
        // The original ordinal is the final key, giving stable ties without sort scratch allocations.
        std::sort(workspace.order_indices.begin(),
                  workspace.order_indices.end(),
                  [&](size_t lhs, size_t rhs)
                  {
                      size_t column = 0;
                      for (auto term : rule.order())
                      {
                          const auto left = workspace.order_scores[lhs * width + column];
                          const auto right = workspace.order_scores[rhs * width + column++];
                          if (left != right)
                              return term.direction() == OrderDirection::MIN ? left < right : left > right;
                      }
                      return lhs < rhs;
                  });
        if (stop())
            return false;
        // Convert the sorted source indices into an in-place permutation.
        for (size_t i = 0; i < workspace.order_indices.size(); ++i)
        {
            auto current = i;
            while (workspace.order_indices[current] != i)
            {
                const auto next = workspace.order_indices[current];
                std::swap(choice.bindings()[current], choice.bindings()[next]);
                workspace.order_indices[current] = current;
                current = next;
            }
            workspace.order_indices[current] = current;
        }
        return !stop() && emit(std::move(choice));
    }

public:
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             EmitConcept<Choice<Category>> Emit,
             StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool
    emit(RuleEvaluationContext<ExtFamilyTag, Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Emit& emit, const Stop& stop) const
    {
        const auto& planning_state = context.planning_state;
        auto& workspace = *context.choose_workspace;
        const auto rule = m_rule;
        const auto rule_variant = m_variant;
        if (!ext::rule_is_applicable(rule, state, planning_state, *context.environment))
            return true;
        auto state_context = context.make_dl_context(state);
        const auto denotation = evaluate<Kind>(rule.feature(), state_context);
        return emit_choice(context, workspace, rule, rule_variant, state, planning_state, denotation.views(), emit, stop);
    }
};

}  // namespace runir::kr::ps::ext::detail

#endif
