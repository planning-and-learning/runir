// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_PROPOSITIONAL_ADAPTORS_MODULE_HPP_
#define PYRUNIR_KR_PROPOSITIONAL_ADAPTORS_MODULE_HPP_

#include "pyrunir/kr/features/module.hpp"

#include <nanobind/nanobind.h>

namespace runir::kr::propositional
{

/// The propositions: records of the propositional repository.
void bind_module_definitions(nb::module_& m);

}  // namespace runir::kr::propositional

namespace runir::kr::propositional::adaptors
{

/// The propositional features: records of the policy repository, inserted through its binding.
void bind_module_definitions(nb::module_& m, runir::kr::features::RepositoryBinding& repository);

}  // namespace runir::kr::propositional::adaptors

#endif
