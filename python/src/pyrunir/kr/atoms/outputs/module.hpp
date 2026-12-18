// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_ATOMS_OUTPUTS_MODULE_HPP_
#define PYRUNIR_KR_ATOMS_OUTPUTS_MODULE_HPP_

#include "pyrunir/kr/features/module.hpp"

#include <nanobind/nanobind.h>

namespace runir::kr::atoms::outputs
{

void bind_module_definitions(nb::module_& m);

}  // namespace runir::kr::atoms::outputs

#endif
