// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_DESCRIPTION_LOGIC_CNF_GRAMMAR_BINDINGS_HPP_
#define PYRUNIR_KR_DESCRIPTION_LOGIC_CNF_GRAMMAR_BINDINGS_HPP_

#include "module.hpp"

namespace runir::kr::description_logic
{

void bind_cnf_grammar_records(nb::module_& m);
void bind_cnf_grammar_non_terminal(nb::module_& m);
void bind_cnf_grammar_grammar(nb::module_& m);
void bind_cnf_grammar_repository(nb::module_& m);
void bind_cnf_grammar_translate(nb::module_& m);
void bind_cnf_grammar_generate(nb::module_& m);

}  // namespace runir::kr::description_logic

#endif
