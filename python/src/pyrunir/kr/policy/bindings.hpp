// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_POLICY_BINDINGS_HPP_
#define PYRUNIR_KR_POLICY_BINDINGS_HPP_

#include "module.hpp"

#include <runir/kr/policy/declarations.hpp>

namespace runir::kr::policy
{

using RepositoryBinding = nb::class_<Repository>;

void bind_module(nb::module_& m, RepositoryBinding& repository);
void bind_program(nb::module_& m, RepositoryBinding& repository);
void bind_rule(nb::module_& m, RepositoryBinding& repository);
void bind_program_executor(nb::module_& m);
void bind_conditions(nb::module_& m, RepositoryBinding& repository);
void bind_effects(nb::module_& m, RepositoryBinding& repository);
void bind_module_factory(nb::module_& m);
void bind_parser(nb::module_& m);
void bind_structural_termination(nb::module_& m);

}  // namespace runir::kr::policy

#endif
