// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/module.hpp"

#include <nanobind/stl/string.h>
#include <runir/kr/ps/base/dl/parser.hpp>
#include <runir/kr/ps/base/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>

namespace runir::kr::ps::base::dl
{

void bind_parser(nb::module_& m)
{
    m.def(
        "parse_sketch",
        [](const std::string& description, const tyr::formalism::PlanningDomain& domain, runir::kr::ps::base::Repository& repository)
        { return runir::kr::ps::base::dl::parse_sketch(description, domain.domain(), repository); },
        nb::arg("description"),
        nb::arg("domain"),
        nb::arg("repository"));
}

}  // namespace runir::kr::ps::base::dl
