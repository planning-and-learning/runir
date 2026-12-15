// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#pragma once

// The writers, comparisons and hashes kept out of line (urd::out_of_line: declarations.hpp) for the builders of
// runir::kr::relational::QueryRepository, instantiated in runir's kr/relational/syntax/formatter.cpp: included by every source that defines such writers and writes
// these builders, so that it calls them instead of instantiating them once more (brokkr's template rules T3, T16).
#include "runir/kr/relational/syntax/query_builder.hpp"
#include "runir/kr/relational/syntax/query_repository.hpp"

#include <urd/out_of_line_instantiations.hpp>

URD_OUT_OF_LINE_EXTERN(runir::kr::relational::QueryRepository, 13)
