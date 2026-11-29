// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_DL_INCOMPLETE_STRUCTURAL_TERMINATION_HPP_
#define RUNIR_KR_PS_BASE_DL_INCOMPLETE_STRUCTURAL_TERMINATION_HPP_

#include "runir/kr/ps/base/declarations.hpp"
#include "runir/kr/ps/base/repository.hpp"
#include "runir/kr/ps/dl/incomplete_structural_termination_data.hpp"
#include "runir/kr/ps/dl/structural_termination.hpp"

namespace runir::kr::ps::base::dl
{

/// Decides structural termination of the sketch with the incomplete
/// syntactic rule-elimination procedure of incomplete_sieve.pdf Section 5.1
/// (cases R1-R3 with feature marking). A "terminating" verdict is sound
/// (Theorem 4); "unknown" is not a proof of non-termination -- use
/// structural_termination() for the complete test. On an unknown verdict,
/// the result lists the surviving rules with their blocking reasons. Disable
/// use_memory_scc_scope to use one global opponent scope.
runir::kr::ps::dl::IncompleteStructuralTerminationResult<runir::kr::BaseFamilyTag>
incomplete_structural_termination(SketchView sketch, bool use_memory_scc_scope = runir::kr::ps::dl::default_use_memory_scc_scope);

}  // namespace runir::kr::ps::base::dl

#endif
