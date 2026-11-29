// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "bindings.hpp"
#include "pyrunir/kr/uns/dl/module.hpp"
#include "pyrunir/module.hpp"

#include <runir/kr/uns/repository.hpp>

namespace runir::kr::uns
{

void bind_module_definitions(nb::module_& m)
{
    auto repository = RepositoryBinding(m, "Repository");
    bind_classifier_literal(m);
    bind_classifier_clause(m);
    bind_classifier(m);
    bind_repository(m, repository);

    auto dl = m.def_submodule("dl");
    runir::kr::uns::dl::bind_module_definitions(dl, repository);

    bind_serialization();
}

}  // namespace runir::kr::uns
