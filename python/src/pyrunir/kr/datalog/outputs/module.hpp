// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_DATALOG_OUTPUTS_MODULE_HPP_
#define PYRUNIR_KR_DATALOG_OUTPUTS_MODULE_HPP_

#include "pyrunir/kr/features/module.hpp"

#include <nanobind/nanobind.h>

namespace runir::kr::datalog::outputs
{

/// The Datalog features and their programs: records of the policy repository, inserted through its binding.
void bind_module_definitions(nb::module_& m, runir::kr::features::RepositoryBinding& repository);

}  // namespace runir::kr::datalog::outputs

#endif
