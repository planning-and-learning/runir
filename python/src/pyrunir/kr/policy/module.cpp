// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "bindings.hpp"
#include "pyrunir/kr/policy/dl/module.hpp"
#include "pyrunir/kr/policy/program_bindings.hpp"
#include "pyrunir/module.hpp"

#include <runir/kr/policy/dl/incomplete_structural_termination_data.hpp>
#include <runir/kr/policy/formatter.hpp>
#include <runir/kr/policy/proof_status.hpp>
#include <runir/kr/policy/repository.hpp>

namespace runir::kr::policy
{

void bind_module_definitions(nb::module_& m)
{
    nb::enum_<ProofStatus>(m, "ProofStatus")
        .value("SUCCESS", ProofStatus::SUCCESS)
        .value("FAILURE", ProofStatus::FAILURE)
        .value("OUT_OF_TIME", ProofStatus::OUT_OF_TIME)
        .value("OUT_OF_STATES", ProofStatus::OUT_OF_STATES);
    nb::enum_<dl::IncompleteStructuralTerminationStatus>(m, "IncompleteStructuralTerminationStatus")
        .value("TERMINATING", dl::IncompleteStructuralTerminationStatus::TERMINATING)
        .value("UNKNOWN", dl::IncompleteStructuralTerminationStatus::UNKNOWN);

    auto repository = RepositoryBinding(m, "Repository");
    runir::kr::python::bind_program_records(m, repository);
    bind_rule(m, repository);
    bind_module(m, repository);
    bind_program(m, repository);
    runir::kr::python::bind_repository(m, repository);
    bind_program_executor(m);

    auto dl = m.def_submodule("dl");
    runir::kr::policy::dl::bind_module_definitions(dl, repository);
}

}  // namespace runir::kr::policy
