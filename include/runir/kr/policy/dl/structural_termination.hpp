// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DL_STRUCTURAL_TERMINATION_HPP_
#define RUNIR_KR_POLICY_DL_STRUCTURAL_TERMINATION_HPP_

#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/dl/structural_termination_data.hpp"

namespace runir::kr::policy::dl
{

/// Decides structural termination of the extended module with the
/// incomplete syntactic elimination followed by complete Sieve on projected
/// residual memory components. The policy graphs have (feature valuation,
/// memory state) vertices (bonet-et-al-icaps2024.pdf, Theorem 10). Load and choose
/// rules use explicit effects, then apply Phi(r) preservation to unconstrained
/// features that do not mention the bound register r. This checks forward
/// execution termination, not completeness of backtracking search. Do and call rules are treated conservatively
/// because they may change the planning state or transfer control to another
/// module. On failure, the result carries a canonical counterexample graph
/// lifted onto the module's full feature axes. The incomplete preprocessing
/// can be disabled; use_memory_scc_scope only affects that preprocessing.
ModuleStructuralTerminationResult structural_termination(ModuleView module_,
                                                         std::size_t max_features = runir::kr::policy::dl::default_max_features,
                                                         bool use_incomplete_preprocessing = runir::kr::policy::dl::default_use_incomplete_preprocessing,
                                                         bool use_memory_scc_scope = runir::kr::policy::dl::default_use_memory_scc_scope);

/// Conservative structural termination check for a module program. Each module
/// must structurally terminate, and the inter-module call graph must be
/// acyclic. Recursive module calls are reported non-terminating because the
/// ICAPS 2024 paper leaves modular acyclicity/termination as future work.
/// use_memory_scc_scope only affects each module's incomplete preprocessing.
ProgramStructuralTerminationResult structural_termination(ProgramView program,
                                                          std::size_t max_features = runir::kr::policy::dl::default_max_features,
                                                          bool use_incomplete_preprocessing = runir::kr::policy::dl::default_use_incomplete_preprocessing,
                                                          bool use_memory_scc_scope = runir::kr::policy::dl::default_use_memory_scc_scope);

}  // namespace runir::kr::policy::dl

#endif
