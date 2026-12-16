// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "bindings.hpp"
#include "cnf_grammar/module.hpp"
#include "grammar/module.hpp"
#include "pyrunir/module.hpp"
#include "semantics/module.hpp"

namespace runir::kr::description_logic
{

void bind_module_definitions(nb::module_& m)
{
    bind_input(m);

    auto semantics_module = m.def_submodule("semantics");
    bind_semantics_module_definitions(semantics_module);
    m.attr("Repository") = semantics_module.attr("Repository");

    auto grammar_module = m.def_submodule("grammar");
    bind_grammar_module_definitions(grammar_module);

    auto cnf_module = m.def_submodule("cnf_grammar");
    bind_cnf_grammar_module_definitions(cnf_module);

    bind_concept_serialization();
    bind_role_serialization();
    bind_constructor_serialization();
    bind_denotation_serialization();
}

}  // namespace runir::kr::description_logic
