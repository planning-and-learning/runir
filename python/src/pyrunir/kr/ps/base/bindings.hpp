// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_PS_BASE_BINDINGS_HPP_
#define PYRUNIR_KR_PS_BASE_BINDINGS_HPP_

#include "module.hpp"

#include <runir/kr/ps/base/declarations.hpp>

namespace runir::kr::ps::base
{

using RepositoryBinding = nb::class_<Repository>;

void bind_rule(nb::module_& m, RepositoryBinding& repository);
void bind_sketch(nb::module_& m, RepositoryBinding& repository);
void bind_sketch_executor(nb::module_& m);

}  // namespace runir::kr::ps::base

#endif
