// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_ANALYSIS_INCOMPLETE_STRUCTURAL_TERMINATION_HPP_
#define RUNIR_KR_POLICY_ANALYSIS_INCOMPLETE_STRUCTURAL_TERMINATION_HPP_

#include "runir/kr/policy/analysis/incomplete_structural_termination_data.hpp"
#include "runir/kr/policy/analysis/structural_termination_analysis.hpp"
#include "runir/kr/policy/declarations.hpp"

namespace runir::kr::policy
{

/// Applies the sound but incomplete syntactic proof inside the recurrent
/// components of a module. Disable use_memory_scc_scope to use one global
/// opponent scope. An unknown result is not a proof of non-termination.
runir::kr::policy::IncompleteStructuralTerminationResult
incomplete_structural_termination(ModuleView module_, bool use_memory_scc_scope = runir::kr::policy::default_use_memory_scc_scope);

/// Applies the incomplete proof to every module and additionally rejects
/// unresolved or recursive module calls.
ProgramIncompleteStructuralTerminationResult incomplete_structural_termination(ProgramView program,
                                                                               bool use_memory_scc_scope = runir::kr::policy::default_use_memory_scc_scope);

}  // namespace runir::kr::policy

#endif
