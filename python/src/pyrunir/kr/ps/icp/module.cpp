// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "bindings.hpp"
#include "pyrunir/kr/ps/icp/dl/module.hpp"
#include "pyrunir/kr/ps/program_bindings.hpp"
#include "pyrunir/module.hpp"

#include <runir/kr/ps/icp/formatter.hpp>
#include <runir/kr/ps/icp/repository.hpp>

namespace runir::kr::ps::icp
{

void bind_module_definitions(nb::module_& m)
{
    auto repository = RepositoryBinding(m, "Repository");
    bind_indexical(m, repository);
    runir::kr::python::bind_program_records<IcpFamilyTag>(m, repository);
    bind_rule(m, repository);
    bind_module(m, repository);
    bind_program(m, repository);
    runir::kr::python::bind_repository(m, repository);
    bind_program_executor(m);

    auto dl = m.def_submodule("dl");
    runir::kr::ps::icp::dl::bind_module_definitions(dl, repository);

    bind_serialization();
}

}  // namespace runir::kr::ps::icp
