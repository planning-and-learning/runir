// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_MODULE_HPP_
#define PYRUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_MODULE_HPP_

#include "pyrunir/kr/features/module.hpp"

#include <nanobind/nanobind.h>

namespace runir::kr::description_logic::outputs
{

/// The description logic's features: records of the policy repository, inserted through its binding.
void bind_module_definitions(nb::module_& m, runir::kr::features::RepositoryBinding& repository);
void bind_parser(nb::module_& m);

}  // namespace runir::kr::description_logic::outputs

#endif
