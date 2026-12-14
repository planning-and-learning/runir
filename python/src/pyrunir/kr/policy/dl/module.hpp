// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_POLICY_DL_MODULE_HPP_
#define PYRUNIR_KR_POLICY_DL_MODULE_HPP_

#include "../bindings.hpp"

#include <nanobind/nanobind.h>

namespace nb = nanobind;

namespace runir::kr::policy::dl
{

void bind_module_definitions(nb::module_& m, RepositoryBinding& repository);

}  // namespace runir::kr::policy::dl

#endif
