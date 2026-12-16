// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/policy/semantics/program_executor_detail.hpp"
#include "runir/kr/policy/semantics/program_executor.hpp"

#include <runir/kr/relational/syntax/repository.hpp>

namespace runir::kr::policy
{

template class SuccessorExpander<tyr::LiftedTag>;

template class InternedExecutionStorage<tyr::LiftedTag>;
template class TransientExecutionStorage<tyr::LiftedTag>;

template ProgramStateView<tyr::LiftedTag>
SuccessorExpander<tyr::LiftedTag>::materialize<ProgramStateView<tyr::LiftedTag>>(const ProgramStateView<tyr::LiftedTag>&);

template policy::ProgramStep<tyr::LiftedTag, StorageStoredState<InternedExecutionStorage<tyr::LiftedTag>>>
SuccessorExpander<tyr::LiftedTag>::apply_choice<runir::kr::description_logic::ConceptTag, ProgramStateView<tyr::LiftedTag>>(ProgramStateView<tyr::LiftedTag>,
                                                                                                             const detail::Choice<runir::kr::description_logic::ConceptTag>&,
                                                                                                             ProgramSearchStatistics&);

template policy::ProgramStep<tyr::LiftedTag, StorageStoredState<InternedExecutionStorage<tyr::LiftedTag>>>
SuccessorExpander<tyr::LiftedTag>::apply_choice<runir::kr::description_logic::RoleTag, ProgramStateView<tyr::LiftedTag>>(ProgramStateView<tyr::LiftedTag>,
                                                                                                          const detail::Choice<runir::kr::description_logic::RoleTag>&,
                                                                                                          ProgramSearchStatistics&);

template ProgramStateView<tyr::LiftedTag>
SuccessorExpander<tyr::LiftedTag, TransientExecutionStorage<tyr::LiftedTag>>::materialize<ProgramStateBuilderView<tyr::LiftedTag>>(
    const ProgramStateBuilderView<tyr::LiftedTag>&);

template policy::ProgramStep<tyr::LiftedTag, StorageStoredState<TransientExecutionStorage<tyr::LiftedTag>>>
SuccessorExpander<tyr::LiftedTag, TransientExecutionStorage<tyr::LiftedTag>>::apply_choice<runir::kr::description_logic::ConceptTag, ProgramStateBuilderView<tyr::LiftedTag>>(
    ProgramStateBuilderView<tyr::LiftedTag>,
    const detail::Choice<runir::kr::description_logic::ConceptTag>&,
    ProgramSearchStatistics&);

template policy::ProgramStep<tyr::LiftedTag, StorageStoredState<TransientExecutionStorage<tyr::LiftedTag>>>
SuccessorExpander<tyr::LiftedTag, TransientExecutionStorage<tyr::LiftedTag>>::apply_choice<runir::kr::description_logic::RoleTag, ProgramStateBuilderView<tyr::LiftedTag>>(
    ProgramStateBuilderView<tyr::LiftedTag>,
    const detail::Choice<runir::kr::description_logic::RoleTag>&,
    ProgramSearchStatistics&);

template auto find_solution<tyr::LiftedTag>(runir::kr::TaskContextPtr<tyr::LiftedTag> task_context,
                                            ProgramView program,
                                            const ProgramSearchOptions<tyr::LiftedTag>& options) -> ProgramProofResults<tyr::LiftedTag>;

}  // namespace runir::kr::policy
