// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/ps/base/sketch_executor.hpp"

#include "runir/kr/dl/semantics/denotation_repository.hpp"
#include "runir/kr/ps/base/detail/proof_search.hpp"

#include <runir/kr/database/syntax/query_repository.hpp>

namespace runir::kr::ps::base
{

template class SuccessorExpander<tyr::GroundTag>;
template class SuccessorExpander<tyr::LiftedTag>;

template auto find_solution<tyr::GroundTag>(const runir::kr::TaskContextPtr<tyr::GroundTag>& task_context,
                                            SketchView sketch,
                                            const SketchSearchOptions<tyr::GroundTag>& options) -> SketchProofResults<tyr::GroundTag>;

template auto find_solution<tyr::LiftedTag>(const runir::kr::TaskContextPtr<tyr::LiftedTag>& task_context,
                                            SketchView sketch,
                                            const SketchSearchOptions<tyr::LiftedTag>& options) -> SketchProofResults<tyr::LiftedTag>;

}  // namespace runir::kr::ps::base
