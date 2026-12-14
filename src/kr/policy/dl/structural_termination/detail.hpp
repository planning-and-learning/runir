// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DL_STRUCTURAL_TERMINATION_DETAIL_HPP_
#define RUNIR_KR_POLICY_DL_STRUCTURAL_TERMINATION_DETAIL_HPP_

#include "kr/policy/structural_termination/detail.hpp"
#include "runir/kr/policy/dl/incomplete_structural_termination.hpp"
#include "runir/kr/policy/dl/structural_termination.hpp"

#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::policy::dl::detail
{

using Analysis = runir::kr::policy::detail::PolicyAnalysis<Repository>;

Analysis analyze_module(ModuleView module_);

ModuleStructuralTerminationResult make_result(ModuleView module_, const Analysis& analysis, const runir::kr::policy::detail::PolicySieveResult& sieve_result);
runir::kr::policy::dl::IncompleteStructuralTerminationResult
make_incomplete_result(ModuleView module_, const Analysis& analysis, const runir::kr::policy::detail::IncompletePolicyResult& policy_result);

urd::Store<urd::sequence<RuleVariantView>> find_recursive_call_rules(ProgramView program);

}  // namespace runir::kr::policy::dl::detail

#endif
