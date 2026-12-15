// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "bindings.hpp"
#include "pyrunir/module.hpp"

#include <runir/kr/policy/syntax/repository.hpp>

namespace runir::kr::classifier
{

void bind_module_definitions(nb::module_& m)
{
    bind_classifier_literal(m);
    bind_classifier_clause(m);
    bind_classifier(m);
    bind_parser(m);
    bind_classifier_factory(m);
}

}  // namespace runir::kr::classifier
