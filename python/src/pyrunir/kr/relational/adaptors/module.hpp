// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_RELATIONAL_ADAPTORS_MODULE_HPP_
#define PYRUNIR_KR_RELATIONAL_ADAPTORS_MODULE_HPP_

#include "pyrunir/kr/features/module.hpp"

#include <nanobind/nanobind.h>

namespace runir::kr::relational::adaptors
{

/// The relational features (a query, n_value): records of the policy repository, inserted through its binding; their
/// queries' statistics and optimization.
void bind_module_definitions(nb::module_& m, runir::kr::features::RepositoryBinding& repository);

}  // namespace runir::kr::relational::adaptors

#endif
