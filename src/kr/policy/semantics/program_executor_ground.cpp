// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/policy/semantics/program_executor_detail.hpp"
#include "runir/kr/policy/semantics/program_executor.hpp"

#include <runir/kr/relational/syntax/repository.hpp>

namespace runir::kr::policy
{

template class SuccessorExpander<tyr::GroundTag>;

template class InternedExecutionStorage<tyr::GroundTag>;
template class TransientExecutionStorage<tyr::GroundTag>;

template ProgramStateView<tyr::GroundTag>
SuccessorExpander<tyr::GroundTag>::materialize<ProgramStateView<tyr::GroundTag>>(const ProgramStateView<tyr::GroundTag>&);

template policy::ProgramStep<tyr::GroundTag, StorageStoredState<InternedExecutionStorage<tyr::GroundTag>>>
SuccessorExpander<tyr::GroundTag>::apply_choice<runir::kr::description_logic::ConceptTag, ProgramStateView<tyr::GroundTag>>(ProgramStateView<tyr::GroundTag>,
                                                                                                             const detail::Choice<runir::kr::description_logic::ConceptTag>&,
                                                                                                             ProgramSearchStatistics&);

template policy::ProgramStep<tyr::GroundTag, StorageStoredState<InternedExecutionStorage<tyr::GroundTag>>>
SuccessorExpander<tyr::GroundTag>::apply_choice<runir::kr::description_logic::RoleTag, ProgramStateView<tyr::GroundTag>>(ProgramStateView<tyr::GroundTag>,
                                                                                                          const detail::Choice<runir::kr::description_logic::RoleTag>&,
                                                                                                          ProgramSearchStatistics&);

template ProgramStateView<tyr::GroundTag>
SuccessorExpander<tyr::GroundTag, TransientExecutionStorage<tyr::GroundTag>>::materialize<ProgramStateBuilderView<tyr::GroundTag>>(
    const ProgramStateBuilderView<tyr::GroundTag>&);

template policy::ProgramStep<tyr::GroundTag, StorageStoredState<TransientExecutionStorage<tyr::GroundTag>>>
SuccessorExpander<tyr::GroundTag, TransientExecutionStorage<tyr::GroundTag>>::apply_choice<runir::kr::description_logic::ConceptTag, ProgramStateBuilderView<tyr::GroundTag>>(
    ProgramStateBuilderView<tyr::GroundTag>,
    const detail::Choice<runir::kr::description_logic::ConceptTag>&,
    ProgramSearchStatistics&);

template policy::ProgramStep<tyr::GroundTag, StorageStoredState<TransientExecutionStorage<tyr::GroundTag>>>
SuccessorExpander<tyr::GroundTag, TransientExecutionStorage<tyr::GroundTag>>::apply_choice<runir::kr::description_logic::RoleTag, ProgramStateBuilderView<tyr::GroundTag>>(
    ProgramStateBuilderView<tyr::GroundTag>,
    const detail::Choice<runir::kr::description_logic::RoleTag>&,
    ProgramSearchStatistics&);

template auto find_solution<tyr::GroundTag>(runir::kr::TaskContextPtr<tyr::GroundTag> task_context,
                                            ProgramView program,
                                            const ProgramSearchOptions<tyr::GroundTag>& options) -> ProgramProofResults<tyr::GroundTag>;

}  // namespace runir::kr::policy
