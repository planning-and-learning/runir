// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/ps/icp/program_executor.hpp"

#include "runir/kr/dl/repository.hpp"
#include "runir/kr/dl/semantics/denotation_repository.hpp"
#include "runir/kr/ps/icp/detail/proof_search.hpp"
#include "runir/kr/ps/icp/repository.hpp"

#include <runir/kr/database/syntax/query_repository.hpp>

namespace runir::kr::ps::icp
{

template auto find_solution<tyr::GroundTag>(const TaskContextPtr<tyr::GroundTag>&, ProgramView, const ProgramSearchOptions<tyr::GroundTag>&)
    -> ProgramProofResults<tyr::GroundTag>;

template auto find_solution<tyr::LiftedTag>(const TaskContextPtr<tyr::LiftedTag>&, ProgramView, const ProgramSearchOptions<tyr::LiftedTag>&)
    -> ProgramProofResults<tyr::LiftedTag>;

}
