// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "bindings.hpp"
#include "pyrunir/module.hpp"

namespace runir::kr::description_logic
{

void bind_grammar_module_definitions(nb::module_& m)
{
    bind_grammar_records(m);
    bind_grammar_non_terminal(m);
    bind_grammar_repository(m);
    bind_grammar_grammar(m);
    bind_grammar_factory(m);
    bind_grammar_parser(m);
}

}  // namespace runir::kr::description_logic
