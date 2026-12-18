// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_INDEXICALS_MODULE_HPP_
#define PYRUNIR_KR_INDEXICALS_MODULE_HPP_

#include <nanobind/nanobind.h>

namespace runir::kr::indexicals
{

namespace nb = nanobind;

/// The registers and call arguments, read through the indexicals repository (nested in the features repository).
void bind_module_definitions(nb::module_& m);

}  // namespace runir::kr::indexicals

#endif
