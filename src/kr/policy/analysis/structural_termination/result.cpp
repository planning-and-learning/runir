// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module_detail.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

namespace runir::kr::policy::detail
{

ModuleStructuralTerminationResult make_result(ModuleView module_, const Analysis& analysis, const runir::kr::policy::detail::PolicySieveResult& sieve_result)
{
    return runir::kr::policy::detail::materialize_result<ModuleStructuralTerminationResult, ModulePolicyGraph>(
        module_,
        analysis,
        sieve_result,
        [module_](std::uint64_t booleans, std::uint64_t numericals, std::size_t memory_position)
        { return ModulePolicyGraphVertexLabel(booleans, numericals, module_.memory_states()[static_cast<std::ptrdiff_t>(memory_position)]); });
}

}  // namespace runir::kr::policy::detail
