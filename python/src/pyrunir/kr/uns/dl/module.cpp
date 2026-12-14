// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "bindings.hpp"
#include "pyrunir/module.hpp"

#include <runir/kr/policy/repository.hpp>

namespace runir::kr::uns::dl
{

void bind_module_definitions(nb::module_& m)
{
    bind_parser(m);
    bind_classifier_factory(m);
}

}  // namespace runir::kr::uns::dl
