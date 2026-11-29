// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "detail.hpp"
#include "runir/kr/ps/base/repository.hpp"
#include "runir/kr/ps/base/sketch_view.hpp"

namespace runir::kr::ps::base::dl::detail
{

runir::kr::ps::dl::IncompleteStructuralTerminationResult<runir::kr::BaseFamilyTag>
make_incomplete_result(SketchView sketch, const Analysis& analysis, const runir::kr::ps::detail::IncompletePolicyResult& policy_result)
{
    return runir::kr::ps::detail::materialize_incomplete_result<runir::kr::ps::dl::IncompleteStructuralTerminationResult<runir::kr::BaseFamilyTag>>(
        sketch,
        analysis,
        policy_result);
}

}  // namespace runir::kr::ps::base::dl::detail
