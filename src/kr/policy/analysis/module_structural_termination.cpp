// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/analysis/structural_termination.hpp"

#include "runir/kr/policy/syntax/module_view.hpp"
#include "structural_termination/module_detail.hpp"

namespace runir::kr::policy
{

ModuleStructuralTerminationResult
structural_termination(ModuleView module_, std::size_t max_features, bool use_incomplete_preprocessing, bool use_memory_scc_scope)
{
    const auto analysis = detail::analyze_module(module_);
    if (!use_incomplete_preprocessing)
        return detail::make_result(module_, analysis, runir::kr::policy::detail::sieve_policy(analysis.policy, max_features, false));

    const auto incomplete_result = runir::kr::policy::detail::incomplete_structural_termination(analysis.policy, use_memory_scc_scope);
    auto result = detail::make_result(module_, analysis, runir::kr::policy::detail::sieve_policy(analysis.policy, max_features, incomplete_result));
    result.incomplete_result = detail::make_incomplete_result(module_, analysis, incomplete_result);
    return result;
}

}  // namespace runir::kr::policy
