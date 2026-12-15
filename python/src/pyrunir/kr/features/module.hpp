// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_FEATURES_MODULE_HPP_
#define PYRUNIR_KR_FEATURES_MODULE_HPP_

#include <nanobind/nanobind.h>
#include <runir/kr/policy/declarations.hpp>

namespace nb = nanobind;

namespace runir::kr::features
{

/// The features' records live in the policy repository: they are inserted through its binding.
using RepositoryBinding = nb::class_<runir::kr::policy::Repository>;

void bind_module_definitions(nb::module_& m);

}  // namespace runir::kr::features

namespace runir::kr::features::dl
{

void bind_module_definitions(nb::module_& m, runir::kr::features::RepositoryBinding& repository);
void bind_parser(nb::module_& m);

}  // namespace runir::kr::features::dl

#endif
