// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_ATOMS_MODULE_HPP_
#define PYRUNIR_KR_ATOMS_MODULE_HPP_

#include <nanobind/nanobind.h>

namespace runir::kr::atoms
{

namespace nb = nanobind;

/// The atoms of predicates in the state or the goal, read through the atoms repository (nested in the features
/// repository).
void bind_module_definitions(nb::module_& m);

}  // namespace runir::kr::atoms

#endif
