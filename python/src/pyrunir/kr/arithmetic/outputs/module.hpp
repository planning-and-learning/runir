// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_ARITHMETIC_OUTPUTS_MODULE_HPP_
#define PYRUNIR_KR_ARITHMETIC_OUTPUTS_MODULE_HPP_

#include "pyrunir/kr/features/module.hpp"

#include <nanobind/nanobind.h>

namespace runir::kr::arithmetic
{

/// The terms and arithmetic atoms: records of the arithmetic repository.
void bind_module_definitions(nb::module_& m);

}  // namespace runir::kr::arithmetic

namespace runir::kr::arithmetic::outputs
{

/// The arithmetic features: records of the policy repository, inserted through its binding.
void bind_module_definitions(nb::module_& m, runir::kr::features::RepositoryBinding& repository);

}  // namespace runir::kr::arithmetic::outputs

#endif
