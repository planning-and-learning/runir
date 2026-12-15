// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/syntax/formatter.hpp"

#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/policy/syntax/memory_state_view.hpp"

#include <fmt/format.h>
#include <fmt/ranges.h>
#include <urd/config.hpp>
#include <urd/format.hpp>
#include <yggdrasil/formatting/cista_formatters.hpp>


fmt::format_context::iterator fmt::formatter<runir::kr::policy::ModulePolicyGraphVertexLabel>::format(const runir::kr::policy::ModulePolicyGraphVertexLabel& value,
                                                                                        fmt::format_context& context) const
{ return fmt::format_to(context.out(), "(booleans={}, numericals={}, memory={})", value.boolean_values, value.numerical_values, value.memory_state.name()); }

fmt::format_context::iterator fmt::formatter<runir::kr::policy::ModuleStructuralTerminationResult>::format(const runir::kr::policy::ModuleStructuralTerminationResult& value,
                                                                                             fmt::format_context& context) const
{
    if (value.is_terminating())
        return fmt::format_to(context.out(), "ModuleStructuralTerminationResult(terminating)");
    // A non-terminating module has a SIEVE counterexample.
    URD_ASSUME(value.sieve_result.has_value());
    return fmt::format_to(context.out(),
                          "ModuleStructuralTerminationResult(non-terminating, counterexample with {} vertices and {} edges)",
                          value.sieve_result->counterexample->num_vertices(),
                          value.sieve_result->counterexample->num_edges());
}

fmt::format_context::iterator fmt::formatter<runir::kr::policy::ProgramStructuralTerminationResult>::format(const runir::kr::policy::ProgramStructuralTerminationResult& value,
                                                                                              fmt::format_context& context) const
{
    return fmt::format_to(context.out(),
                          "ProgramStructuralTerminationResult({}, {} modules, {} recursive calls)",
                          value.is_terminating() ? "terminating" : "non-terminating",
                          value.module_results.size(),
                          value.recursive_call_rules.size());
}

fmt::format_context::iterator fmt::formatter<runir::kr::policy::IncompleteStructuralTerminationResult>::format(
    const runir::kr::policy::IncompleteStructuralTerminationResult& value,
    fmt::format_context& context) const
{
    if (value.is_terminating())
        return fmt::format_to(context.out(), "ModuleIncompleteStructuralTerminationResult(terminating)");
    return fmt::format_to(context.out(), "ModuleIncompleteStructuralTerminationResult(unknown, {} surviving rules)", value.surviving_rules.size());
}

fmt::format_context::iterator
fmt::formatter<runir::kr::policy::ProgramIncompleteStructuralTerminationResult>::format(const runir::kr::policy::ProgramIncompleteStructuralTerminationResult& value,
                                                                          fmt::format_context& context) const
{
    return fmt::format_to(context.out(),
                          "ProgramIncompleteStructuralTerminationResult({}, {} modules, {} recursive calls)",
                          value.is_terminating() ? "terminating" : "unknown",
                          value.module_results.size(),
                          value.recursive_call_rules.size());
}
