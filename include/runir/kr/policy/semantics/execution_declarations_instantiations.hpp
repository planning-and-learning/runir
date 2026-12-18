// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#pragma once

// The writers, comparisons and hashes kept out of line (urd::out_of_line: execution_declarations.hpp) for the builders of
// runir::kr::policy::ControlRepository, runir::kr::policy::GroundExecutionRepository, runir::kr::policy::LiftedExecutionRepository,
// instantiated in runir's kr/policy/formatter_execution.cpp: included by every source that defines such writers and writes these builders, so that it
// calls them instead of instantiating them once more (brokkr's template rules T3, T16).
#include "runir/kr/policy/semantics/execution_declarations.hpp"
#include "runir/kr/policy/semantics/execution_repository.hpp"
#include "runir/kr/policy/semantics/execution_repository_types.hpp"

#include <urd/out_of_line_instantiations.hpp>

URD_OUT_OF_LINE_EXTERN(runir::kr::policy::ControlRepository, 3)
URD_OUT_OF_LINE_EXTERN(runir::kr::policy::GroundExecutionRepository, 1)
URD_OUT_OF_LINE_EXTERN(runir::kr::policy::LiftedExecutionRepository, 1)
