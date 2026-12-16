// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_DESCRIPTION_LOGIC_BINDINGS_HPP_
#define PYRUNIR_KR_DESCRIPTION_LOGIC_BINDINGS_HPP_

#include "module.hpp"

#include <runir/kr/description_logic/declarations.hpp>

namespace runir::kr::description_logic
{

void bind_input(nb::module_& m);

}  // namespace runir::kr::description_logic

#endif
