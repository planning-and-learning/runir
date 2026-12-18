// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_SUCCESSOR_EXPANDER_DECL_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_SUCCESSOR_EXPANDER_DECL_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/policy/semantics/evaluation_environment.hpp"
#include "runir/kr/policy/semantics/execution_storage.hpp"
#include "runir/kr/policy/semantics/labeled_node.hpp"
#include "runir/kr/policy/semantics/rule_evaluator_concepts.hpp"
#include "runir/kr/policy/semantics/successor_expander_detail.hpp"
#include "runir/kr/policy/syntax/program_view.hpp"
#include "runir/kr/policy/syntax/rule_variant_view.hpp"

#include <optional>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/nodes/node_concepts.hpp>
#include <tyr/planning/states/state_view_concepts.hpp>

namespace runir::kr::policy
{

/// Returned choices, states and steps must not outlive this expander (its execution storage holds them).
template<tyr::TaskKind Kind, runir::kr::features::EvaluationModeTag Mode = runir::kr::features::DeltaEvaluationTag>
class SuccessorExpander
{
public:
    using StoredState = StoredProgramState<Kind>;
    using Step = policy::ProgramStep<Kind>;

    SuccessorExpander(runir::kr::TaskContextPtr<Kind> task_context, ProgramView program);

    [[nodiscard]] const runir::kr::TaskContextPtr<Kind>& task_context() const noexcept { return m_task_context; }

    EvaluationEnvironment<Kind, Mode>& environment() noexcept { return m_rule_evaluators.environment(); }

    [[nodiscard]] ProgramStateBuilderView<Kind> view(const StoredState& state) const { return m_rule_evaluators.storage().view(state); }

    /// Create the entry module with empty registers and arguments, and no caller.
    StoredState initial_state(const tyr::planning::StateBuilderView<Kind>& state);

    /// Continue from an interned program state reached under this task and program, e.g. a proof graph vertex.
    StoredState start_state(ProgramStateView<Kind> state);

    /// Emit a program step or a compact Choose obligation in natural rule and binding order.
    /// A matching Backtrack emits only failure; Policy rules are batched after other ordinary rules.
    /// Return true on exhaustion; emit returning false or stop returning true ends enumeration.
    /// Count applied successors and caller returns, not Choice descriptors or failure markers.
    /// Callbacks may intern the source (urd insert), but must not generate successors or apply choices. Apply choices after enumeration.
    template<ProgramStateViewConcept<Kind> S, typename Emit, policy::StopConcept Stop>
        requires policy::EmitConcept<Emit, policy::ProgramStep<Kind>> && policy::EmitConcept<Emit, detail::Choice>
    bool for_each_successor(S state, ProgramSearchStatistics& statistics, const Emit& emit, const Stop& stop);

    /// Apply the current admitted binding without advancing its cursor; an exhausted choice reports FAILURE.
    template<ProgramStateViewConcept<Kind> S>
    Step apply_choice(S state, const detail::Choice& choice, ProgramSearchStatistics& statistics);

    /// Find the first rule that admits this planning successor; control-only rules do not match planning actions.
    std::optional<RuleVariantView> matching_rule(ProgramStateView<Kind> state, const policy::LabeledNode<Kind>& candidate);

    /// Apply one rule, using a supplied planning successor for Do, Action, or Policy.
    /// Load, Choose, Call, and Control rules derive their own control transition.
    /// Backtrack emits failure without requiring a planning successor.
    std::optional<Step> apply(ProgramStateBuilderView<Kind> state, RuleVariantView rule, std::optional<policy::LabeledNode<Kind>> candidate = std::nullopt);

private:
    // Validate borrowed views before evaluating features or modifying the execution repository.
    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    void validate_planning_state(const S& state) const;

    template<ProgramStateViewConcept<Kind> S>
    void validate_source(S state) const;

    /// With no emitted rule outcome, return to the caller or report an open top-level state.
    /// Restore caller control and bindings while retaining the planning state reached by the callee.
    template<ProgramStateViewConcept<Kind> S, tyr::planning::StateBuilderViewConcept<Kind> PS>
    Step fallback(S state, const PS& planning_state);

    runir::kr::TaskContextPtr<Kind> m_task_context;
    ProgramView m_program;
    /// The prepared rules, and the execution storage and evaluation environment they use.
    detail::RuleEvaluators<Kind, Mode> m_rule_evaluators;

    ExecutionStorage<Kind>& storage() noexcept { return m_rule_evaluators.storage(); }
};

#ifndef RUNIR_HEADER_INSTANTIATION

extern template class SuccessorExpander<tyr::GroundTag>;
extern template class SuccessorExpander<tyr::LiftedTag>;

extern template policy::ProgramStep<tyr::GroundTag>
SuccessorExpander<tyr::GroundTag>::apply_choice<ProgramStateBuilderView<tyr::GroundTag>>(ProgramStateBuilderView<tyr::GroundTag>,
                                                                                         const detail::Choice&,
                                                                                         ProgramSearchStatistics&);

extern template policy::ProgramStep<tyr::LiftedTag>
SuccessorExpander<tyr::LiftedTag>::apply_choice<ProgramStateBuilderView<tyr::LiftedTag>>(ProgramStateBuilderView<tyr::LiftedTag>,
                                                                                         const detail::Choice&,
                                                                                         ProgramSearchStatistics&);

#endif

}  // namespace runir::kr::policy

#endif
