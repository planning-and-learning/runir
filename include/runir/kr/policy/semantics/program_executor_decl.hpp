// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_PROGRAM_EXECUTOR_DECL_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_PROGRAM_EXECUTOR_DECL_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/semantics/program_executor_data.hpp"

namespace runir::kr::policy
{
/// Execute greedily, retry ordinary alternatives with and_backtracking, or prove every continuation with universal.
/// Requires whole-program structural termination and throws std::invalid_argument otherwise, unless throw_on_cycle is set:
/// then it throws std::runtime_error when the search reaches a state on its current path.
/// Each Choose needs one successful binding; universal search requires every enabled Choose rule.
/// ALL memoizes every state and returns the full explored graph, including rejected branches.
/// NONE and CHOICE return only a selected solution or diagnostic path; they never retain the full graph.
/// Materializing that returned path is separate from search memorization. Unmemorized states may be expanded again.
/// Limits count work across attempted bindings; only successful non-universal searches from the initial state return a plan.
template<tyr::TaskKind Kind>
auto find_solution(const runir::kr::TaskContextPtr<Kind>& task_context, ProgramView program, const ProgramSearchOptions<Kind>& options)
    -> ProgramProofResults<Kind>;

#ifndef RUNIR_HEADER_INSTANTIATION

extern template auto find_solution<tyr::GroundTag>(const runir::kr::TaskContextPtr<tyr::GroundTag>& task_context,
                                                   ProgramView program,
                                                   const ProgramSearchOptions<tyr::GroundTag>& options) -> ProgramProofResults<tyr::GroundTag>;

extern template auto find_solution<tyr::LiftedTag>(const runir::kr::TaskContextPtr<tyr::LiftedTag>& task_context,
                                                   ProgramView program,
                                                   const ProgramSearchOptions<tyr::LiftedTag>& options) -> ProgramProofResults<tyr::LiftedTag>;

#endif

}  // namespace runir::kr::policy

#endif
