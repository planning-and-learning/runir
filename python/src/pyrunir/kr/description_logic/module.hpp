// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_DESCRIPTION_LOGIC_MODULE_HPP_
#define PYRUNIR_KR_DESCRIPTION_LOGIC_MODULE_HPP_

#include <nanobind/nanobind.h>

namespace runir::kr::description_logic
{

namespace nb = nanobind;

void bind_module_definitions(nb::module_& m);

/// The serialization hooks of the types this module binds (pyyggdrasil.serialization), once they are bound.
void bind_concept_serialization();
void bind_role_serialization();
void bind_constructor_serialization();
void bind_denotation_serialization();

}

#endif
