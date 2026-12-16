// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_DESCRIPTION_LOGIC_CNF_GRAMMAR_CONVERSIONS_HPP_
#define PYRUNIR_KR_DESCRIPTION_LOGIC_CNF_GRAMMAR_CONVERSIONS_HPP_

// The conversions from Python of the builders of the CNF grammars: declared here, instantiated once in conversions.cpp, so that a source that binds a builder
// compiles its own kind's conversions only, not those of every kind its children reach (brokkr's template rule T5).

#include "pyrunir/module.hpp"

#include <runir/kr/description_logic/syntax/cnf_grammar/repository.hpp>
#include <urd/python/conversion_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

URD_PYTHON_CONVERSIONS(extern,
                       runir::kr::description_logic::cnf_grammar::Repository,
                       ygg::formalism::symbol_types_t<runir::kr::description_logic::cnf_grammar::Repository>,
                       56)

#endif
