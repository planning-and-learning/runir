// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_PROPOSITIONAL_MODULE_HPP_
#define PYRUNIR_KR_PROPOSITIONAL_MODULE_HPP_

#include <nanobind/nanobind.h>

namespace runir::kr::propositional
{

namespace nb = nanobind;

/// The propositions: records of the propositional repository, read through it (nested in the features repository).
void bind_module_definitions(nb::module_& m);

}  // namespace runir::kr::propositional

#endif
