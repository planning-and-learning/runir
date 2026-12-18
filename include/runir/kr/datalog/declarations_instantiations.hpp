// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#pragma once

// The writers, comparisons and hashes kept out of line (urd::out_of_line: declarations.hpp) for the builders of
// runir::kr::datalog::Repository, instantiated in runir's kr/datalog/formatter.cpp: included by every source that defines such writers and writes
// these builders, so that it calls them instead of instantiating them once more (brokkr's template rules T3, T16).
#include "runir/kr/datalog/syntax/aggregate_builder.hpp"
#include "runir/kr/datalog/syntax/atom_builder.hpp"
#include "runir/kr/datalog/syntax/program_builder.hpp"
#include "runir/kr/datalog/syntax/relation_symbol_builder.hpp"
#include "runir/kr/datalog/syntax/repository.hpp"
#include "runir/kr/datalog/syntax/rule_builder.hpp"

#include <urd/out_of_line_instantiations.hpp>

URD_OUT_OF_LINE_EXTERN(runir::kr::datalog::Repository, 8)
