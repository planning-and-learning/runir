// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "bindings.hpp"
#include "pyrunir/kr/ps/base/dl/module.hpp"
#include "pyrunir/kr/ps/program_bindings.hpp"
#include "pyrunir/module.hpp"

#include <runir/kr/ps/base/repository.hpp>

namespace runir::kr::ps::base
{

void bind_module_definitions(nb::module_& m)
{
    auto repository = RepositoryBinding(m, "Repository");
    bind_rule(m, repository);
    bind_sketch(m, repository);
    runir::kr::python::bind_repository(m, repository);
    bind_sketch_executor(m);

    auto dl = m.def_submodule("dl");
    runir::kr::ps::base::dl::bind_module_definitions(dl, repository);

    bind_serialization();
}

}  // namespace runir::kr::ps::base
