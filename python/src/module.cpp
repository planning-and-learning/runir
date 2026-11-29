// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/module.hpp"

#include <nanobind/nanobind.h>

namespace nb = nanobind;

namespace runir
{

NB_MODULE(_pyrunir, m) { bind_module_definitions(m); }

}  // namespace runir
