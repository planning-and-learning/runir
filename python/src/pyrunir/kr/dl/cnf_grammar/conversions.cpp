// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The conversions from Python of the builders of the CNF grammars (conversions.hpp).

#include "pyrunir/kr/dl/cnf_grammar/conversions.hpp"

URD_PYTHON_CONVERSIONS(,
                       runir::kr::dl::cnf_grammar::ConstructorRepository,
                       ygg::formalism::symbol_types_t<runir::kr::dl::cnf_grammar::ConstructorRepository>,
                       62)
