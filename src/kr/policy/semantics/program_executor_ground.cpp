// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/policy/semantics/program_executor.hpp"
#include "runir/kr/policy/semantics/program_executor_detail.hpp"

#include <runir/kr/relational/syntax/repository.hpp>

namespace runir::kr::policy
{

template class SuccessorExpander<tyr::GroundTag>;

template class ExecutionStorage<tyr::GroundTag>;

template policy::ProgramStep<tyr::GroundTag>
SuccessorExpander<tyr::GroundTag>::apply_choice<ProgramStateBuilderView<tyr::GroundTag>>(ProgramStateBuilderView<tyr::GroundTag>,
                                                                                         const detail::Choice&,
                                                                                         ProgramSearchStatistics&);

template auto find_solution<tyr::GroundTag>(const runir::kr::TaskContextPtr<tyr::GroundTag>& task_context,
                                            ProgramView program,
                                            const ProgramSearchOptions<tyr::GroundTag>& options) -> ProgramProofResults<tyr::GroundTag>;

}  // namespace runir::kr::policy
