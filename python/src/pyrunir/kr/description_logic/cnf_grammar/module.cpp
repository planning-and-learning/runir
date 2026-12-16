// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "bindings.hpp"
#include "pyrunir/module.hpp"

namespace runir::kr::description_logic
{

void bind_cnf_grammar_module_definitions(nb::module_& m)
{
    bind_cnf_grammar_records(m);
    bind_cnf_grammar_non_terminal(m);
    bind_cnf_grammar_repository(m);
    bind_cnf_grammar_grammar(m);
    bind_cnf_grammar_translate(m);
    bind_cnf_grammar_generate(m);
}

}  // namespace runir::kr::description_logic
