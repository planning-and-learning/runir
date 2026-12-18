// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "bindings.hpp"
#include "outputs/module.hpp"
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

    auto outputs_module = m.def_submodule("outputs");
    outputs::bind_module_definitions(outputs_module);

    bind_concept_serialization();
    bind_role_serialization();
    bind_constructor_serialization();
}

}  // namespace runir::kr::description_logic
