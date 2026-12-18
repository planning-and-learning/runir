// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_MEASURES_MODULE_HPP_
#define PYRUNIR_KR_MEASURES_MODULE_HPP_

#include <nanobind/nanobind.h>

namespace runir::kr::measures
{

namespace nb = nanobind;

/// The measures, read through the measures repository (nested in the features repository).
void bind_module_definitions(nb::module_& m);

}  // namespace runir::kr::measures

#endif
