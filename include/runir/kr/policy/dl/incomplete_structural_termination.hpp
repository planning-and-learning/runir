// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DL_INCOMPLETE_STRUCTURAL_TERMINATION_HPP_
#define RUNIR_KR_POLICY_DL_INCOMPLETE_STRUCTURAL_TERMINATION_HPP_

#include "runir/kr/policy/dl/structural_termination_analysis.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/dl/incomplete_structural_termination_data.hpp"

namespace runir::kr::policy::dl
{

/// Applies the sound but incomplete syntactic proof inside the recurrent
/// components of a module. Disable use_memory_scc_scope to use one global
/// opponent scope. An unknown result is not a proof of non-termination.
runir::kr::policy::dl::IncompleteStructuralTerminationResult
incomplete_structural_termination(ModuleView module_, bool use_memory_scc_scope = runir::kr::policy::dl::default_use_memory_scc_scope);

/// Applies the incomplete proof to every module and additionally rejects
/// unresolved or recursive module calls.
ProgramIncompleteStructuralTerminationResult incomplete_structural_termination(ProgramView program,
                                                                               bool use_memory_scc_scope = runir::kr::policy::dl::default_use_memory_scc_scope);

}  // namespace runir::kr::policy::dl

#endif
