// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_EXT_SUCCESSOR_EXPANDER_DECL_HPP_
#define RUNIR_KR_PS_EXT_SUCCESSOR_EXPANDER_DECL_HPP_

#include "runir/datasets/successors.hpp"
#include "runir/kr/declarations.hpp"
#include "runir/kr/dl/semantics/evaluation_policy.hpp"
#include "runir/kr/ps/ext/detail/execution_step.hpp"
#include "runir/kr/ps/ext/detail/rule_evaluators.hpp"
#include "runir/kr/ps/ext/evaluation_environment.hpp"
#include "runir/kr/ps/ext/execution_storage.hpp"
#include "runir/kr/ps/ext/program_view.hpp"
#include "runir/kr/ps/rule_evaluator_concepts.hpp"
#include "runir/kr/ps/rule_variant_view.hpp"

#include <optional>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/nodes/node_concepts.hpp>
#include <tyr/planning/states/state_view_concepts.hpp>

namespace runir::kr::ps::ext
{

/// Returned choices must not outlive this expander.
/// With TransientExecutionStorage, returned states and steps must not outlive it either.
template<tyr::TaskKind Kind,
         ExecutionStorageConcept<Kind> ExecutionStorage = InternedExecutionStorage<Kind>,
         runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy = runir::kr::dl::semantics::DefaultEvaluationPolicy<Kind>>
class SuccessorExpander
{
public:
    using StoredState = StorageStoredState<ExecutionStorage>;
    using Step = ProgramStep<ExtFamilyTag, Kind, StorageStoredState<ExecutionStorage>>;

    SuccessorExpander(runir::kr::TaskContextPtr<Kind> task_context, ProgramView program);

    [[nodiscard]] const runir::kr::TaskContextPtr<Kind>& get_task_context() const noexcept { return m_task_context; }

    EvaluationEnvironment<Kind, EvaluationPolicy>& get_environment() noexcept { return m_rule_evaluators.get_environment(); }

    [[nodiscard]] StorageStateView<ExecutionStorage> view(const StoredState& state) const { return m_storage.view(state); }

    /// Create the entry module with empty registers and arguments, and no caller.
    StoredState initial_state(const tyr::planning::StateBuilderView<Kind>& state);

    /// Continue from an interned program state reached under this task and program, e.g. a proof graph vertex.
    StoredState start_state(ProgramStateView<Kind> state);

    /// Intern selected output states and, in CHOICE mode, sources with Choose obligations.
    template<urd::ViewOf<ProgramState<Kind>> S>
    ProgramStateView<Kind> materialize(const S& state);

    /// Emit a program step or a compact Choose obligation in natural rule and binding order.
    /// A matching Backtrack emits only failure; effectful Sketch rules are batched after other ordinary rules.
    /// Return true on exhaustion; emit returning false or stop returning true ends enumeration.
    /// Count applied successors and caller returns, not Choice descriptors or failure markers.
    /// Callbacks may materialize the source, but must not generate successors or apply choices. Apply choices after enumeration.
    template<urd::ViewOf<ProgramState<Kind>> S, typename Emit, StopConcept Stop>
        requires EmitConcept<Emit, ProgramStep<ExtFamilyTag, Kind, StorageStoredState<ExecutionStorage>>>
                 && EmitConcept<Emit, detail::Choice<runir::kr::dl::ConceptTag>> && EmitConcept<Emit, detail::Choice<runir::kr::dl::RoleTag>>
    bool for_each_successor(S state, ProgramSearchStatistics& statistics, const Emit& emit, const Stop& stop);

    /// Apply the current admitted binding without advancing its cursor; an exhausted choice reports FAILURE.
    template<runir::kr::dl::CategoryTag Category, urd::ViewOf<ProgramState<Kind>> S>
    Step apply_choice(S state, const detail::Choice<Category>& choice, ProgramSearchStatistics& statistics);

    /// Find the first rule that admits this planning successor; control-only rules do not match planning actions.
    std::optional<RuleVariantView> matching_rule(ProgramStateView<Kind> state, const runir::datasets::LabeledPlanningNode<Kind>& candidate);

    /// Apply one rule, using a supplied planning successor for Do, Action, or a Sketch with effects.
    /// Load, Choose, Call, and empty-effect Sketch rules derive their own control transition.
    /// Backtrack emits failure without requiring a planning successor.
    std::optional<Step>
    apply(StorageStateView<ExecutionStorage> state, RuleVariantView rule, std::optional<runir::datasets::LabeledPlanningNode<Kind>> candidate = std::nullopt);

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
    ExecutionStorage m_storage;
    detail::RuleEvaluators<Kind, EvaluationPolicy> m_rule_evaluators;
};

#ifndef RUNIR_HEADER_INSTANTIATION

extern template class SuccessorExpander<tyr::GroundTag>;
extern template class SuccessorExpander<tyr::LiftedTag>;

extern template ProgramStateView<tyr::GroundTag>
SuccessorExpander<tyr::GroundTag>::materialize<ProgramStateView<tyr::GroundTag>>(const ProgramStateView<tyr::GroundTag>&);

extern template ProgramStep<ExtFamilyTag, tyr::GroundTag, StorageStoredState<InternedExecutionStorage<tyr::GroundTag>>>
SuccessorExpander<tyr::GroundTag>::apply_choice<runir::kr::dl::ConceptTag, ProgramStateView<tyr::GroundTag>>(ProgramStateView<tyr::GroundTag>,
                                                                                                             const detail::Choice<runir::kr::dl::ConceptTag>&,
                                                                                                             ProgramSearchStatistics&);

extern template ProgramStep<ExtFamilyTag, tyr::GroundTag, StorageStoredState<InternedExecutionStorage<tyr::GroundTag>>>
SuccessorExpander<tyr::GroundTag>::apply_choice<runir::kr::dl::RoleTag, ProgramStateView<tyr::GroundTag>>(ProgramStateView<tyr::GroundTag>,
                                                                                                          const detail::Choice<runir::kr::dl::RoleTag>&,
                                                                                                          ProgramSearchStatistics&);

extern template ProgramStateView<tyr::GroundTag>
SuccessorExpander<tyr::GroundTag, TransientExecutionStorage<tyr::GroundTag>>::materialize<ProgramStateBuilderView<tyr::GroundTag>>(
    const ProgramStateBuilderView<tyr::GroundTag>&);

extern template ProgramStep<ExtFamilyTag, tyr::GroundTag, StorageStoredState<TransientExecutionStorage<tyr::GroundTag>>>
SuccessorExpander<tyr::GroundTag, TransientExecutionStorage<tyr::GroundTag>>::apply_choice<runir::kr::dl::ConceptTag, ProgramStateBuilderView<tyr::GroundTag>>(
    ProgramStateBuilderView<tyr::GroundTag>,
    const detail::Choice<runir::kr::dl::ConceptTag>&,
    ProgramSearchStatistics&);

extern template ProgramStep<ExtFamilyTag, tyr::GroundTag, StorageStoredState<TransientExecutionStorage<tyr::GroundTag>>>
SuccessorExpander<tyr::GroundTag, TransientExecutionStorage<tyr::GroundTag>>::apply_choice<runir::kr::dl::RoleTag, ProgramStateBuilderView<tyr::GroundTag>>(
    ProgramStateBuilderView<tyr::GroundTag>,
    const detail::Choice<runir::kr::dl::RoleTag>&,
    ProgramSearchStatistics&);

extern template ProgramStateView<tyr::LiftedTag>
SuccessorExpander<tyr::LiftedTag>::materialize<ProgramStateView<tyr::LiftedTag>>(const ProgramStateView<tyr::LiftedTag>&);

extern template ProgramStep<ExtFamilyTag, tyr::LiftedTag, StorageStoredState<InternedExecutionStorage<tyr::LiftedTag>>>
SuccessorExpander<tyr::LiftedTag>::apply_choice<runir::kr::dl::ConceptTag, ProgramStateView<tyr::LiftedTag>>(ProgramStateView<tyr::LiftedTag>,
                                                                                                             const detail::Choice<runir::kr::dl::ConceptTag>&,
                                                                                                             ProgramSearchStatistics&);

extern template ProgramStep<ExtFamilyTag, tyr::LiftedTag, StorageStoredState<InternedExecutionStorage<tyr::LiftedTag>>>
SuccessorExpander<tyr::LiftedTag>::apply_choice<runir::kr::dl::RoleTag, ProgramStateView<tyr::LiftedTag>>(ProgramStateView<tyr::LiftedTag>,
                                                                                                          const detail::Choice<runir::kr::dl::RoleTag>&,
                                                                                                          ProgramSearchStatistics&);

extern template ProgramStateView<tyr::LiftedTag>
SuccessorExpander<tyr::LiftedTag, TransientExecutionStorage<tyr::LiftedTag>>::materialize<ProgramStateBuilderView<tyr::LiftedTag>>(
    const ProgramStateBuilderView<tyr::LiftedTag>&);

extern template ProgramStep<ExtFamilyTag, tyr::LiftedTag, StorageStoredState<TransientExecutionStorage<tyr::LiftedTag>>>
SuccessorExpander<tyr::LiftedTag, TransientExecutionStorage<tyr::LiftedTag>>::apply_choice<runir::kr::dl::ConceptTag, ProgramStateBuilderView<tyr::LiftedTag>>(
    ProgramStateBuilderView<tyr::LiftedTag>,
    const detail::Choice<runir::kr::dl::ConceptTag>&,
    ProgramSearchStatistics&);

extern template ProgramStep<ExtFamilyTag, tyr::LiftedTag, StorageStoredState<TransientExecutionStorage<tyr::LiftedTag>>>
SuccessorExpander<tyr::LiftedTag, TransientExecutionStorage<tyr::LiftedTag>>::apply_choice<runir::kr::dl::RoleTag, ProgramStateBuilderView<tyr::LiftedTag>>(
    ProgramStateBuilderView<tyr::LiftedTag>,
    const detail::Choice<runir::kr::dl::RoleTag>&,
    ProgramSearchStatistics&);

#endif

}  // namespace runir::kr::ps::ext

#endif
