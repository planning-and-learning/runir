// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "detail.hpp"
#include "runir/kr/policy/module_view.hpp"
#include "runir/kr/policy/repository.hpp"

namespace runir::kr::policy::dl::detail
{

runir::kr::policy::dl::IncompleteStructuralTerminationResult
make_incomplete_result(ModuleView module_, const Analysis& analysis, const runir::kr::policy::detail::IncompletePolicyResult& policy_result)
{
    return runir::kr::policy::detail::materialize_incomplete_result<runir::kr::policy::dl::IncompleteStructuralTerminationResult>(
        module_,
        analysis,
        policy_result);
}

}  // namespace runir::kr::policy::dl::detail
