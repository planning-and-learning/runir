// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#pragma once

// The writers, comparisons and hashes kept out of line (urd::out_of_line: declarations.hpp) for the builders of
// runir::kr::ps::ext::ControlRepository, runir::kr::ps::ext::GroundExecutionRepository, runir::kr::ps::ext::LiftedExecutionRepository,
// runir::kr::ps::icp::ControlRepository, runir::kr::ps::icp::GroundExecutionRepository, runir::kr::ps::icp::LiftedExecutionRepository, instantiated in runir's
// kr/ps/formatter_ext_execution.cpp, formatter_icp_execution.cpp: included by every source that defines such writers and writes these builders, so that it
// calls them instead of instantiating them once more (brokkr's template rules T3, T16).
#include "runir/kr/ps/execution_repository.hpp"
#include "runir/kr/ps/ext/execution_declarations.hpp"
#include "runir/kr/ps/ext/execution_repository_types.hpp"
#include "runir/kr/ps/icp/execution_declarations.hpp"
#include "runir/kr/ps/icp/execution_repository_types.hpp"

#include <urd/out_of_line_instantiations.hpp>

URD_OUT_OF_LINE_EXTERN(runir::kr::ps::ext::ControlRepository, 2)
URD_OUT_OF_LINE_EXTERN(runir::kr::ps::ext::GroundExecutionRepository, 1)
URD_OUT_OF_LINE_EXTERN(runir::kr::ps::ext::LiftedExecutionRepository, 1)
URD_OUT_OF_LINE_EXTERN(runir::kr::ps::icp::ControlRepository, 1)
URD_OUT_OF_LINE_EXTERN(runir::kr::ps::icp::GroundExecutionRepository, 1)
URD_OUT_OF_LINE_EXTERN(runir::kr::ps::icp::LiftedExecutionRepository, 1)
