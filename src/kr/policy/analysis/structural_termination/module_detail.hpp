// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_SRC_POLICY_ANALYSIS_STRUCTURAL_TERMINATION_MODULE_DETAIL_HPP_
#define RUNIR_KR_SRC_POLICY_ANALYSIS_STRUCTURAL_TERMINATION_MODULE_DETAIL_HPP_

#include "kr/policy/analysis/structural_termination/detail.hpp"
#include "runir/kr/policy/analysis/incomplete_structural_termination.hpp"
#include "runir/kr/policy/analysis/structural_termination.hpp"

#include <cstddef>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::policy::detail
{

using Analysis = runir::kr::policy::detail::PolicyAnalysis<Repository>;

Analysis analyze_module(ModuleView module_);

/// The program as one qualitative policy over its features: every module's rules, its memory states after the previous
/// modules', and from first_descend on a descend rule per call of a known callee, from the call's source to the callee's
/// entry. An infinite run loops in one activation or descends forever: either is a cycle of this policy.
struct ProgramAnalysis
{
    Analysis analysis;
    std::size_t first_descend = 0;
    urd::Store<urd::sequence<RuleVariantView>> unresolved_call_rules;
};

ProgramAnalysis analyze_program(ProgramView program);

ModuleStructuralTerminationResult make_result(ModuleView module_, const Analysis& analysis, const runir::kr::policy::detail::PolicySieveResult& sieve_result);
runir::kr::policy::IncompleteStructuralTerminationResult
make_incomplete_result(ModuleView module_, const Analysis& analysis, const runir::kr::policy::detail::IncompletePolicyResult& policy_result);

urd::Store<urd::sequence<RuleVariantView>> find_recursive_call_rules(ProgramView program);

}  // namespace runir::kr::policy::detail

#endif
