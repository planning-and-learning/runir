// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_INDEXICALS_ADAPTORS_MODULE_HPP_
#define PYRUNIR_KR_INDEXICALS_ADAPTORS_MODULE_HPP_

#include "pyrunir/kr/features/module.hpp"

#include <nanobind/nanobind.h>

namespace runir::kr::indexicals
{

/// The registers and call arguments: records of the indexicals repository.
void bind_module_definitions(nb::module_& m);

}  // namespace runir::kr::indexicals

namespace runir::kr::indexicals::adaptors
{

/// The indexical features: records of the policy repository, inserted through its binding.
void bind_module_definitions(nb::module_& m, runir::kr::features::RepositoryBinding& repository);

}  // namespace runir::kr::indexicals::adaptors

#endif
