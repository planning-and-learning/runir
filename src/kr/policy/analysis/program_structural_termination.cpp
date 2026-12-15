// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/analysis/structural_termination.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "structural_termination/module_detail.hpp"

#include <algorithm>
#include <cstddef>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>

namespace runir::kr::policy
{

namespace detail
{

urd::Store<urd::sequence<RuleVariantView>> find_recursive_call_rules(ProgramView program)
{
    const auto program_analysis = analyze_program(program);
    auto result = program_analysis.unresolved_call_rules;
    auto surviving = runir::kr::policy::incomplete_structural_termination(program_analysis.analysis.policy).cyclic_rule_positions();
    std::ranges::sort(surviving);
    for (const auto rule_position : surviving)
        if (rule_position >= program_analysis.first_descend)
            result.push_back(program_analysis.analysis.rules[rule_position]);
    return result;
}

}  // namespace detail

ProgramStructuralTerminationResult
structural_termination(ProgramView program, std::size_t max_features, bool use_incomplete_preprocessing, bool use_memory_scc_scope)
{
    auto result = ProgramStructuralTerminationResult {};
    for (const auto module_ : program.modules())
    {
        auto module_result = structural_termination(module_, max_features, use_incomplete_preprocessing, use_memory_scc_scope);
        if (!module_result.is_terminating())
            result.status = StructuralTerminationStatus::NON_TERMINATING;
        result.module_results.push_back(std::move(module_result));
    }
    result.recursive_call_rules = detail::find_recursive_call_rules(program);
    // The recursion check is incomplete: unbounded recursion leaves termination unknown, unless a module does not terminate.
    if (!result.recursive_call_rules.empty() && result.is_terminating())
        result.status = StructuralTerminationStatus::UNKNOWN;
    return result;
}

}  // namespace runir::kr::policy
