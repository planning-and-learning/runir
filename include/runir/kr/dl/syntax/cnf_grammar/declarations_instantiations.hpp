// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#pragma once

// The writers, comparisons and hashes kept out of line (urd::out_of_line: declarations.hpp) for the builders of
// runir::kr::dl::cnf_grammar::ConstructorRepository, instantiated in runir's kr/dl/cnf_grammar/formatter.cpp: included by every source that defines such
// writers and writes these builders, so that it calls them instead of instantiating them once more (brokkr's template rules T3, T16).
#include "runir/kr/dl/syntax/cnf_grammar/constructor_repository.hpp"

#include <urd/out_of_line_instantiations.hpp>

URD_OUT_OF_LINE_EXTERN(runir::kr::dl::cnf_grammar::ConstructorRepository, 62)
