// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_FEATURES_MODULE_HPP_
#define PYRUNIR_KR_FEATURES_MODULE_HPP_

#include <nanobind/nanobind.h>
#include <runir/kr/features/syntax/repository.hpp>

namespace nb = nanobind;

namespace runir::kr::features
{

/// The features' records live in the features repository: they are inserted through its binding.
using RepositoryBinding = nb::class_<runir::kr::features::Repository>;

void bind_module_definitions(nb::module_& m);
/// The value repository, its builder and its records (register values, call arguments).
void bind_values(nb::module_& m);
void bind_serialization();

}  // namespace runir::kr::features

#endif
