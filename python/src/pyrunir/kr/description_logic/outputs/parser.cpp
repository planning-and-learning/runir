// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/description_logic/outputs/module.hpp"
#include "pyrunir/module.hpp"

#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>
#include <runir/kr/description_logic/outputs/syntax/parser.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/policy/syntax/module_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>
#include <urd/python/sequences/sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::description_logic::outputs
{

void bind_parser(nb::module_& m)
{
    using namespace nb::literals;
    m.def(
        "parse_concept",
        [](const std::string& description,
           const tyr::formalism::PlanningDomain& domain,
           runir::kr::policy::ModuleView module_,
           runir::kr::policy::Repository& repository)
        { return runir::kr::description_logic::outputs::parse_concept(description, domain.domain(), module_, repository); },
        "description"_a,
        "domain"_a,
        "module"_a,
        "repository"_a,
        "Parse a standalone expression in the scope of a module; its registers and arguments may be referenced by name.");

    m.def(
        "parse_role",
        [](const std::string& description,
           const tyr::formalism::PlanningDomain& domain,
           runir::kr::policy::ModuleView module_,
           runir::kr::policy::Repository& repository)
        { return runir::kr::description_logic::outputs::parse_role(description, domain.domain(), module_, repository); },
        "description"_a,
        "domain"_a,
        "module"_a,
        "repository"_a,
        "Parse a standalone expression in the scope of a module; its registers and arguments may be referenced by name.");

    m.def(
        "parse_boolean",
        [](const std::string& description,
           const tyr::formalism::PlanningDomain& domain,
           runir::kr::policy::ModuleView module_,
           runir::kr::policy::Repository& repository)
        { return runir::kr::description_logic::outputs::parse_boolean(description, domain.domain(), module_, repository); },
        "description"_a,
        "domain"_a,
        "module"_a,
        "repository"_a,
        "Parse a standalone expression in the scope of a module; its registers and arguments may be referenced by name.");

    m.def(
        "parse_numerical",
        [](const std::string& description,
           const tyr::formalism::PlanningDomain& domain,
           runir::kr::policy::ModuleView module_,
           runir::kr::policy::Repository& repository)
        { return runir::kr::description_logic::outputs::parse_numerical(description, domain.domain(), module_, repository); },
        "description"_a,
        "domain"_a,
        "module"_a,
        "repository"_a,
        "Parse a standalone expression in the scope of a module; its registers and arguments may be referenced by name.");
}

}  // namespace runir::kr::description_logic::outputs
