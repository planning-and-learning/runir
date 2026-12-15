// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_RELATIONAL_MODULE_HPP_
#define PYRUNIR_KR_RELATIONAL_MODULE_HPP_

#include <nanobind/nanobind.h>

namespace runir::kr::relational
{

namespace nb = nanobind;

/// The relational operations, plans, queries and their evaluation over pyyggdrasil.formalism's free relations.
void bind_module_definitions(nb::module_& m);

}  // namespace runir::kr::relational

#endif
