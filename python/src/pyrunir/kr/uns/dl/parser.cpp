// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/module.hpp"

#include <nanobind/stl/string.h>
#include <runir/kr/uns/dl/parser.hpp>
#include <runir/kr/policy/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>

namespace runir::kr::uns::dl
{

void bind_parser(nb::module_& m)
{
    m.def(
        "parse_classifier",
        [](const std::string& description, const tyr::formalism::PlanningDomain& domain, runir::kr::policy::Repository& repository)
        { return runir::kr::uns::dl::parse_classifier(description, domain.domain(), repository); },
        nb::arg("description"),
        nb::arg("domain"),
        nb::arg("repository"),
        nb::keep_alive<0, 3>());
}

}  // namespace runir::kr::uns::dl
