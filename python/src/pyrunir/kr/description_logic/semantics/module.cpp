// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "bindings.hpp"
#include "pyrunir/module.hpp"

namespace runir::kr::description_logic
{

void bind_semantics_module_definitions(nb::module_& m)
{
    bind_semantics_denotation(m);
    bind_semantics_records(m);
    bind_semantics_constructor(m);
    bind_semantics_repositories(m);
}

}  // namespace runir::kr::description_logic
