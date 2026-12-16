// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/module.hpp"

#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/policy/syntax/parser.hpp>
#include <runir/kr/policy/syntax/module_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>
#include <urd/python/sequences/sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::policy
{

void bind_parser(nb::module_& m)
{
    using namespace nb::literals;
    m.def(
        "parse_module",
        [](const std::string& description, const tyr::formalism::PlanningDomain& domain, runir::kr::policy::Repository& repository)
        { return runir::kr::policy::parse_module(description, domain.domain(), repository); },
        "description"_a,
        "domain"_a,
        "repository"_a);

    m.def(
        "parse_program",
        [](const std::string& description, const tyr::formalism::PlanningDomain& domain, runir::kr::policy::Repository& repository)
        { return runir::kr::policy::parse_program(description, domain.domain(), repository); },
        "description"_a,
        "domain"_a,
        "repository"_a);

    m.def(
        "parse_modules",
        [](const urd::Store<urd::sequence<std::string>>& descriptions, const tyr::formalism::PlanningDomain& domain, runir::kr::policy::Repository& repository)
        { return runir::kr::policy::parse_modules(descriptions, domain.domain(), repository); },
        "descriptions"_a,
        "domain"_a,
        "repository"_a);
}

}  // namespace runir::kr::policy
