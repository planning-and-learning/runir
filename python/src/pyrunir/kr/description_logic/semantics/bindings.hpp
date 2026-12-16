// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_BINDINGS_HPP_
#define PYRUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_BINDINGS_HPP_

#include "module.hpp"

namespace runir::kr::description_logic
{

void bind_semantics_denotation(nb::module_& m);
void bind_semantics_records(nb::module_& m);
void bind_semantics_constructor(nb::module_& m);
void bind_semantics_repositories(nb::module_& m);

}  // namespace runir::kr::description_logic

#endif
