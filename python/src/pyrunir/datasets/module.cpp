// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "pyrunir/module.hpp"

namespace runir::datasets
{

void bind_module_definitions(nb::module_& m)
{
    bind_config(m);
    bind_task_class(m);
    bind_state_graph(m);
    bind_equivalence_graph(m);

    bind_serialization();
}

}  // namespace runir::datasets
