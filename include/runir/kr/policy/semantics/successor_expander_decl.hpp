// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_SUCCESSOR_EXPANDER_DECL_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_SUCCESSOR_EXPANDER_DECL_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/description_logic/semantics/evaluation_policy.hpp"
#include "runir/kr/policy/semantics/successor_expander_detail.hpp"
#include "runir/kr/policy/semantics/evaluation_environment.hpp"
#include "runir/kr/policy/semantics/execution_storage.hpp"
#include "runir/kr/policy/syntax/program_view.hpp"
#include "runir/kr/policy/semantics/labeled_node.hpp"
#include "runir/kr/policy/semantics/rule_evaluator_concepts.hpp"
#include "runir/kr/policy/syntax/rule_variant_view.hpp"

#include <optional>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/nodes/node_concepts.hpp>
#include <tyr/planning/states/state_view_concepts.hpp>

namespace runir::kr::policy
{

/// Returned choices must not outlive this expander.
/// With TransientExecutionStorage, returned states and steps must not outlive it either.
template<tyr::TaskKind Kind,
         ExecutionStorageConcept<Kind> ExecutionStorage = InternedExecutionStorage<Kind>,
         runir::kr::features::EvaluationModeTag Mode = runir::kr::features::DeltaEvaluationTag>
class SuccessorExpander
{
public:
    using StoredState = StorageStoredState<ExecutionStorage>;
    using Step = policy::ProgramStep<Kind, StorageStoredState<ExecutionStorage>>;

    SuccessorExpander(runir::kr::TaskContextPtr<Kind> task_context, ProgramView program);

    [[nodiscard]] const runir::kr::TaskContextPtr<Kind>& task_context() const noexcept { return m_task_context; }

    EvaluationEnvironment<Kind, Mode>& environment() noexcept { return m_rule_evaluators.environment(); }

    [[nodiscard]] StorageStateView<ExecutionStorage> view(const StoredState& state) const { return m_rule_evaluators.storage().view(state); }

    /// Create the entry module with empty registers and arguments, and no caller.
    StoredState initial_state(const tyr::planning::StateBuilderView<Kind>& state);

    /// Continue from an interned program state reached under this task and program, e.g. a proof graph vertex.
    StoredState start_state(ProgramStateView<Kind> state);

    /// Intern selected output states and, in CHOICE mode, sources with Choose obligations.
    template<urd::ViewOf<ProgramState<Kind>> S>
    ProgramStateView<Kind> materialize(const S& state);

    /// Emit a program step or a compact Choose obligation in natural rule and binding order.
    /// A matching Backtrack emits only failure; Policy rules are batched after other ordinary rules.
    /// Return true on exhaustion; emit returning false or stop returning true ends enumeration.
    /// Count applied successors and caller returns, not Choice descriptors or failure markers.
    /// Callbacks may materialize the source, but must not generate successors or apply choices. Apply choices after enumeration.
    template<urd::ViewOf<ProgramState<Kind>> S, typename Emit, policy::StopConcept Stop>
        requires policy::EmitConcept<Emit, policy::ProgramStep<Kind, StorageStoredState<ExecutionStorage>>>
                 && policy::EmitConcept<Emit, detail::Choice<runir::kr::description_logic::ConceptTag>> && policy::EmitConcept<Emit, detail::Choice<runir::kr::description_logic::RoleTag>>
    bool for_each_successor(S state, ProgramSearchStatistics& statistics, const Emit& emit, const Stop& stop);

    /// Apply the current admitted binding without advancing its cursor; an exhausted choice reports FAILURE.
    template<runir::kr::description_logic::ValueCategoryTag Category, urd::ViewOf<ProgramState<Kind>> S>
    Step apply_choice(S state, const detail::Choice<Category>& choice, ProgramSearchStatistics& statistics);

    /// Find the first rule that admits this planning successor; control-only rules do not match planning actions.
    std::optional<RuleVariantView> matching_rule(ProgramStateView<Kind> state, const policy::LabeledNode<Kind>& candidate);

    /// Apply one rule, using a supplied planning successor for Do, Action, or Policy.
    /// Load, Choose, Call, and Control rules derive their own control transition.
    /// Backtrack emits failure without requiring a planning successor.
    std::optional<Step> apply(StorageStateView<ExecutionStorage> state, RuleVariantView rule, std::optional<policy::LabeledNode<Kind>> candidate = std::nullopt);

private:
    // Validate borrowed views before evaluating features or modifying the execution repository.
    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    void validate_planning_state(const S& state) const;

    template<urd::ViewOf<ProgramState<Kind>> S>
    void validate_source(S state) const;

    /// With no emitted rule outcome, return to the caller or report an open top-level state.
    /// Restore caller control and bindings while retaining the planning state reached by the callee.
    template<urd::ViewOf<ProgramState<Kind>> S, tyr::planning::StateBuilderViewConcept<Kind> PS>
    Step fallback(S state, const PS& planning_state);

    runir::kr::TaskContextPtr<Kind> m_task_context;
    ProgramView m_program;
    /// The prepared rules, and the execution storage and evaluation environment they use.
    detail::RuleEvaluators<Kind, ExecutionStorage, Mode> m_rule_evaluators;

    ExecutionStorage& storage() noexcept { return m_rule_evaluators.storage(); }
};

#ifndef RUNIR_HEADER_INSTANTIATION

extern template class SuccessorExpander<tyr::GroundTag>;
extern template class SuccessorExpander<tyr::LiftedTag>;

extern template ProgramStateView<tyr::GroundTag>
SuccessorExpander<tyr::GroundTag>::materialize<ProgramStateView<tyr::GroundTag>>(const ProgramStateView<tyr::GroundTag>&);

extern template policy::ProgramStep<tyr::GroundTag, StorageStoredState<InternedExecutionStorage<tyr::GroundTag>>>
SuccessorExpander<tyr::GroundTag>::apply_choice<runir::kr::description_logic::ConceptTag, ProgramStateView<tyr::GroundTag>>(ProgramStateView<tyr::GroundTag>,
                                                                                                             const detail::Choice<runir::kr::description_logic::ConceptTag>&,
                                                                                                             ProgramSearchStatistics&);

extern template policy::ProgramStep<tyr::GroundTag, StorageStoredState<InternedExecutionStorage<tyr::GroundTag>>>
SuccessorExpander<tyr::GroundTag>::apply_choice<runir::kr::description_logic::RoleTag, ProgramStateView<tyr::GroundTag>>(ProgramStateView<tyr::GroundTag>,
                                                                                                          const detail::Choice<runir::kr::description_logic::RoleTag>&,
                                                                                                          ProgramSearchStatistics&);

extern template ProgramStateView<tyr::GroundTag>
SuccessorExpander<tyr::GroundTag, TransientExecutionStorage<tyr::GroundTag>>::materialize<ProgramStateBuilderView<tyr::GroundTag>>(
    const ProgramStateBuilderView<tyr::GroundTag>&);

extern template policy::ProgramStep<tyr::GroundTag, StorageStoredState<TransientExecutionStorage<tyr::GroundTag>>>
SuccessorExpander<tyr::GroundTag, TransientExecutionStorage<tyr::GroundTag>>::apply_choice<runir::kr::description_logic::ConceptTag, ProgramStateBuilderView<tyr::GroundTag>>(
    ProgramStateBuilderView<tyr::GroundTag>,
    const detail::Choice<runir::kr::description_logic::ConceptTag>&,
    ProgramSearchStatistics&);

extern template policy::ProgramStep<tyr::GroundTag, StorageStoredState<TransientExecutionStorage<tyr::GroundTag>>>
SuccessorExpander<tyr::GroundTag, TransientExecutionStorage<tyr::GroundTag>>::apply_choice<runir::kr::description_logic::RoleTag, ProgramStateBuilderView<tyr::GroundTag>>(
    ProgramStateBuilderView<tyr::GroundTag>,
    const detail::Choice<runir::kr::description_logic::RoleTag>&,
    ProgramSearchStatistics&);

extern template ProgramStateView<tyr::LiftedTag>
SuccessorExpander<tyr::LiftedTag>::materialize<ProgramStateView<tyr::LiftedTag>>(const ProgramStateView<tyr::LiftedTag>&);

extern template policy::ProgramStep<tyr::LiftedTag, StorageStoredState<InternedExecutionStorage<tyr::LiftedTag>>>
SuccessorExpander<tyr::LiftedTag>::apply_choice<runir::kr::description_logic::ConceptTag, ProgramStateView<tyr::LiftedTag>>(ProgramStateView<tyr::LiftedTag>,
                                                                                                             const detail::Choice<runir::kr::description_logic::ConceptTag>&,
                                                                                                             ProgramSearchStatistics&);

extern template policy::ProgramStep<tyr::LiftedTag, StorageStoredState<InternedExecutionStorage<tyr::LiftedTag>>>
SuccessorExpander<tyr::LiftedTag>::apply_choice<runir::kr::description_logic::RoleTag, ProgramStateView<tyr::LiftedTag>>(ProgramStateView<tyr::LiftedTag>,
                                                                                                          const detail::Choice<runir::kr::description_logic::RoleTag>&,
                                                                                                          ProgramSearchStatistics&);

extern template ProgramStateView<tyr::LiftedTag>
SuccessorExpander<tyr::LiftedTag, TransientExecutionStorage<tyr::LiftedTag>>::materialize<ProgramStateBuilderView<tyr::LiftedTag>>(
    const ProgramStateBuilderView<tyr::LiftedTag>&);

extern template policy::ProgramStep<tyr::LiftedTag, StorageStoredState<TransientExecutionStorage<tyr::LiftedTag>>>
SuccessorExpander<tyr::LiftedTag, TransientExecutionStorage<tyr::LiftedTag>>::apply_choice<runir::kr::description_logic::ConceptTag, ProgramStateBuilderView<tyr::LiftedTag>>(
    ProgramStateBuilderView<tyr::LiftedTag>,
    const detail::Choice<runir::kr::description_logic::ConceptTag>&,
    ProgramSearchStatistics&);

extern template policy::ProgramStep<tyr::LiftedTag, StorageStoredState<TransientExecutionStorage<tyr::LiftedTag>>>
SuccessorExpander<tyr::LiftedTag, TransientExecutionStorage<tyr::LiftedTag>>::apply_choice<runir::kr::description_logic::RoleTag, ProgramStateBuilderView<tyr::LiftedTag>>(
    ProgramStateBuilderView<tyr::LiftedTag>,
    const detail::Choice<runir::kr::description_logic::RoleTag>&,
    ProgramSearchStatistics&);

#endif

}  // namespace runir::kr::policy

#endif
