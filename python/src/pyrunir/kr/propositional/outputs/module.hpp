// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_PROPOSITIONAL_OUTPUTS_MODULE_HPP_
#define PYRUNIR_KR_PROPOSITIONAL_OUTPUTS_MODULE_HPP_

#include "pyrunir/kr/features/module.hpp"

#include <nanobind/nanobind.h>

namespace runir::kr::propositional::outputs
{

/// The propositional features: records of its language's repository, inserted through that repository's binding.
void bind_module_definitions(nb::module_& m);

}  // namespace runir::kr::propositional::outputs

#endif
