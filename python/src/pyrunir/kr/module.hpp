// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_MODULE_HPP_
#define PYRUNIR_KR_MODULE_HPP_

#include <nanobind/nanobind.h>

namespace nb = nanobind;

namespace runir::kr
{

void bind_module_definitions(nb::module_& m);
void bind_domain_context(nb::module_& m);
void bind_task_context(nb::module_& m);

}  // namespace runir::kr

#endif
