// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DETAIL_RULE_EVALUATION_CRULE_HPP_
#define RUNIR_KR_POLICY_DETAIL_RULE_EVALUATION_CRULE_HPP_

#include "runir/kr/policy/compatibility.hpp"
#include "runir/kr/policy/detail/execution_step.hpp"
#include "runir/kr/policy/detail/rule_evaluation/context.hpp"
#include "runir/kr/policy/rule_view.hpp"
#include "runir/kr/policy/xcondition_view.hpp"
#include "runir/kr/policy/xeffect_view.hpp"
#include "runir/kr/policy/dl/evaluation.hpp"
#include "runir/kr/policy/labeled_node.hpp"
#include "runir/kr/policy/rule_evaluator_concepts.hpp"

#include <concepts>
#include <functional>
#include <optional>
#include <tyr/formalism/planning/action_view.hpp>
#include <tyr/planning/environments/deterministic/successors/successor_view.hpp>
#include <tyr/planning/nodes/node_view.hpp>
#include <tyr/planning/successors/successor_generator.hpp>
#include <utility>
#include <variant>

namespace runir::kr::policy::detail
{

/// A concept rule (docs/concept-policies.rst): one planning transition by its action, its x-conditions holding of the
/// binding's objects in the source, its x-effects in the transition, its effects too; its module's histories admit it
/// only with progress (next_histories).
template<tyr::TaskKind Kind>
class CruleRuleEvaluator
{
    RuleView<CruleTag> m_rule;
    RuleVariantView m_variant;
    tyr::formalism::ActionVariantView<tyr::LiftedTag> m_action;

    /// The object a reference names: a binding's argument, or a concept register's (none while it is unbound).
    template<urd::ReadsAs<runir::kr::dl::semantics::RegisterValues> R, ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    static std::optional<ygg::uint_t> object(const auto& reference, const R& registers, Binding binding)
    {
        return std::visit(
            [&]<typename Reference>(const Reference& written) -> std::optional<ygg::uint_t>
            {
                if constexpr (std::same_as<Reference, ArgumentPosition>)
                    return static_cast<ygg::uint_t>(binding.value(written.value));  // an object column: the object's index
                else
                    return urd::visit_view(registers,
                                           [&](const auto& values) -> std::optional<ygg::uint_t>
                                           {
                                               const auto value = values.at(written.identifier());
                                               return value.has_value() ? std::optional(ygg::uint_t(value.value().index().value)) : std::nullopt;
                                           });
            },
            reference);
    }

    /// Whether its x-conditions hold of `binding` in `state`'s source context.
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool xconditions_hold(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, Binding binding) const
    {
        auto source = context.make_dl_context(state);
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_)
                               {
                                   for (const auto condition : m_rule.xconditions())
                                   {
                                       const auto found = object(condition.object(), module_.registers(), binding);
                                       if (!found
                                           || evaluate<Kind>(condition.feature(), source).value().test(*found)
                                                  != (condition.operation() == ConditionOperation::BELONGS))
                                           return false;
                                   }
                                   return true;
                               });
    }

    /// Whether its x-effects and effects hold of the transition to `candidate`.
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool effects_hold(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                      State state,
                      const policy::LabeledNode<Kind, Candidate, Binding>& candidate) const
    {
        auto transition = context.make_dl_transition_context(state, candidate);
        const auto xeffects_hold = urd::visit_view(state.module_state(),
                                                   [&](const auto& module_)
                                                   {
                                                       for (const auto effect : m_rule.xeffects())
                                                       {
                                                           const auto found = object(effect.object(), module_.registers(), candidate.label());
                                                           if (!found)
                                                               return false;
                                                           const auto before = evaluate<Kind>(effect.feature(), transition.source_context()).value().test(*found);
                                                           const auto after = evaluate<Kind>(effect.feature(), transition.target_context()).value().test(*found);
                                                           if (effect.operation() == EffectOperation::ENTER ? (before || !after) : (!before || after))
                                                               return false;
                                                       }
                                                       return true;
                                                   });
        return xeffects_hold && is_compatible_with<Kind>(m_rule, transition);
    }

public:
    using RuleTag = CruleTag;

    CruleRuleEvaluator(RuleView<CruleTag> rule, RuleVariantView variant, tyr::formalism::ActionVariantView<tyr::LiftedTag> action) :
        m_rule(rule),
        m_variant(variant),
        m_action(action)
    {
    }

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
        if (!policy::rule_is_applicable(m_rule, state, planning_state, *context.environment))
            return true;
        auto& search = *(*context.task_context)->search_context;
        // Tyr reads a source from a node: one for every binding of this state.
        const auto planning_node = tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::node<Kind>(planning_state), &planning_state.context());
        const auto accept = [&](tyr::planning::ActionBindingView<Kind> binding) { return xconditions_hold(context, state, binding); };
        auto filter = tyr::planning::ActionBindingFilter<Kind> {};
        filter.action = m_action;
        // By reference: a std::function holds a reference inline, and so allocates nothing.
        filter.accept = std::ref(accept);
        filter.stop = std::ref(stop);
        // Each successor is generated from the enumeration's evaluation (a generator holds one at a time).
        const auto actions = search.successor_generator->applicable_actions(planning_node, filter);
        const auto visit = [&](tyr::planning::ActionBindingView<Kind> binding)
        {
            if (stop())
                return false;
            const auto candidate = context.storage->successor(actions, binding);
            context.environment->reset_target();
            const auto borrowed = policy::LabeledNode<Kind, typename Storage::PlanningNode, tyr::planning::ActionBindingView<Kind>> { binding, candidate };
            if (!effects_hold(context, state, borrowed))
                return true;
            if (stop())
                return false;
            const auto labeled =
                policy::LabeledNode<Kind, typename Storage::PlanningNode> { tyr::planning::intern(*search.task->repository(), binding, search.builder), candidate };
            auto step = detail::planning_step(context, state, labeled, m_variant, m_rule.target());
            return !step || emit(std::move(*step));
        };
        return search.successor_generator->for_each_applicable_action_binding(actions, std::ref(visit));
    }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool matches(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                 State state,
                 const policy::LabeledNode<Kind, Candidate, Binding>& candidate) const
    {
        if (!policy::rule_is_applicable(m_rule, state, context.planning_state, *context.environment))
            return false;
        if (!urd::is_interned_as(candidate.label().relation(), m_action))
            return false;
        return xconditions_hold(context, state, candidate.label()) && effects_hold(context, state, candidate);
    }
};

}  // namespace runir::kr::policy::detail

#endif
