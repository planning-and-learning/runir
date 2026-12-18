// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_ARITHMETIC_MODULE_HPP_
#define PYRUNIR_KR_ARITHMETIC_MODULE_HPP_

#include <nanobind/nanobind.h>

namespace runir::kr::arithmetic
{

namespace nb = nanobind;

/// The terms and arithmetic atoms: records of the arithmetic repository, read through it (nested in the features repository).
void bind_module_definitions(nb::module_& m);

}  // namespace runir::kr::arithmetic

#endif
