// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_PS_BASE_DL_BINDINGS_HPP_
#define PYRUNIR_KR_PS_BASE_DL_BINDINGS_HPP_

#include "module.hpp"

namespace runir::kr::ps::base::dl
{

void bind_boolean_feature(nb::module_& m, RepositoryBinding& repository);
void bind_numerical_feature(nb::module_& m, RepositoryBinding& repository);
void bind_condition(nb::module_& m, RepositoryBinding& repository);
void bind_effect(nb::module_& m, RepositoryBinding& repository);
void bind_transition_evaluation_contexts(nb::module_& m);
void bind_parser(nb::module_& m);
void bind_sketch_factory(nb::module_& m);
void bind_structural_termination(nb::module_& m);

}  // namespace runir::kr::ps::base::dl

#endif
