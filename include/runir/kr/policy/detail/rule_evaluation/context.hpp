// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DETAIL_RULE_EVALUATION_CONTEXT_HPP_
#define RUNIR_KR_POLICY_DETAIL_RULE_EVALUATION_CONTEXT_HPP_

#include "runir/kr/policy/detail/rule_evaluation/histories.hpp"
#include "runir/kr/policy/evaluation_environment.hpp"
#include "runir/kr/policy/execution_storage.hpp"
#include "runir/kr/policy/labeled_node.hpp"
#include "runir/kr/policy/rule_evaluator_concepts.hpp"

#include <tyr/planning/environments/deterministic/successors/successor_view.hpp>
#include <tyr/planning/nodes/node_view.hpp>

namespace runir::kr::policy::detail
{

struct DoRuleWorkspace;
struct ChooseRuleWorkspace;

}  // namespace runir::kr::policy::detail

namespace runir::kr::policy
{

/// Borrows execution services and retains one prepared planning-state view for the evaluation.
/// Rule evaluators never own or refer back to an expander.
template<tyr::TaskKind Kind,
         policy::ExecutionStorageConcept<Kind> Storage,
         tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
         runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy>
struct RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>
{
    const runir::kr::TaskContextPtr<Kind>* task_context;
    Storage* storage;
    policy::EvaluationEnvironment<Kind, EvaluationPolicy>* environment;
    policy::detail::DoRuleWorkspace* do_workspace;
    policy::detail::ChooseRuleWorkspace* choose_workspace;
    PlanningState planning_state;

    template<urd::ViewOf<policy::ProgramState<Kind>> State>
    auto make_dl_context(State state)
    {
        environment->select_source(state);
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_) { return environment->make_dl_context(planning_state, module_.arguments(), module_.registers()); });
    }

    /// From this context's planning state to a candidate's (its storage's successor: of another state type, where this
    /// one is registered and the storage builds its successors).
    template<urd::ViewOf<policy::ProgramState<Kind>> State, typename Candidate, ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    auto make_dl_transition_context(State state, const policy::LabeledNode<Kind, Candidate, Binding>& candidate)
    {
        environment->select_source(state);
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_)
                               {
                                   return environment->make_dl_transition_context(planning_state,
                                                                                  candidate.node().state().unpack(),
                                                                                  module_.arguments(),
                                                                                  module_.registers(),
                                                                                  module_.registers());
                               });
    }

    /// The histories after `state`'s planning transition to `candidate` (policy::detail::next_histories), with
    /// `progress` required of the candidate's binding (a concept rule's).
    template<urd::ViewOf<policy::ProgramState<Kind>> State, typename Candidate, ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    std::optional<policy::HistoriesView> planning_histories(State state, const policy::LabeledNode<Kind, Candidate, Binding>& candidate, bool progress)
    {
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_) -> std::optional<policy::HistoriesView>
                               {
                                   const auto mod = urd::interned_view(module_.mod());
                                   const auto previous = urd::interned_view(module_.histories());
                                   if (!mod.indexical())
                                       return previous;
                                   environment->select_source(state);
                                   environment->reset_target();
                                   auto transition = environment->make_dl_transition_context(planning_state,
                                                                                             candidate.node().state().unpack(),
                                                                                             module_.arguments(),
                                                                                             module_.registers(),
                                                                                             module_.registers());
                                   return policy::detail::next_histories(**task_context,
                                                                         mod,
                                                                         previous,
                                                                         transition,
                                                                         progress ? std::optional(candidate.label()) : std::optional<Binding>());
                               });
    }

    /// The histories after `state`'s registers become `target_registers` (a load's or a choice's binding), its planning
    /// state the same (policy::detail::next_histories).
    template<urd::ViewOf<policy::ProgramState<Kind>> State, urd::ReadsAs<runir::kr::dl::semantics::RegisterValues> R>
    std::optional<policy::HistoriesView> binding_histories(State state, const R& target_registers)
    {
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_) -> std::optional<policy::HistoriesView>
                               {
                                   const auto mod = urd::interned_view(module_.mod());
                                   const auto previous = urd::interned_view(module_.histories());
                                   if (!mod.indexical())
                                       return previous;
                                   environment->select_source(state);
                                   environment->reset_target();
                                   auto transition = environment->make_dl_transition_context(planning_state,
                                                                                             planning_state,
                                                                                             module_.arguments(),
                                                                                             module_.registers(),
                                                                                             target_registers);
                                   return policy::detail::next_histories(**task_context,
                                                                         mod,
                                                                         previous,
                                                                         transition,
                                                                         std::optional<tyr::formalism::ActionRowView>());
                               });
    }
};

}  // namespace runir::kr::policy

#endif
