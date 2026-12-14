// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/policy/dl/bindings.hpp"
#include "pyrunir/module.hpp"

#include <nanobind/nanobind.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>
#include <runir/kr/policy/dl/module_factory.hpp>
#include <runir/kr/policy/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>

namespace runir::kr::policy::dl
{

namespace nb = nanobind;

void bind_module_factory(nb::module_& m)
{
    using namespace nb::literals;

    nb::enum_<runir::kr::policy::dl::ModuleSpecification>(m, "ModuleSpecification")
        .value("ON_BONET_ET_AL_ICAPS2024", runir::kr::policy::dl::ModuleSpecification::ON_BONET_ET_AL_ICAPS2024)
        .value("ON_TABLE_BONET_ET_AL_ICAPS2024", runir::kr::policy::dl::ModuleSpecification::ON_TABLE_BONET_ET_AL_ICAPS2024)
        .value("TOWER_BONET_ET_AL_ICAPS2024", runir::kr::policy::dl::ModuleSpecification::TOWER_BONET_ET_AL_ICAPS2024)
        .value("BLOCKS_BONET_ET_AL_ICAPS2024", runir::kr::policy::dl::ModuleSpecification::BLOCKS_BONET_ET_AL_ICAPS2024)
        .value("GRIPPER_FRANCE_ET_AL_AAAI2021", runir::kr::policy::dl::ModuleSpecification::GRIPPER_FRANCE_ET_AL_AAAI2021)
        .value("BLOCKS3OPS_FRANCE_ET_AL_AAAI2021", runir::kr::policy::dl::ModuleSpecification::BLOCKS3OPS_FRANCE_ET_AL_AAAI2021)
        .value("SPANNER_FRANCE_ET_AL_AAAI2021", runir::kr::policy::dl::ModuleSpecification::SPANNER_FRANCE_ET_AL_AAAI2021)
        .value("DELIVERY_FRANCE_ET_AL_AAAI2021", runir::kr::policy::dl::ModuleSpecification::DELIVERY_FRANCE_ET_AL_AAAI2021);

    nb::class_<runir::kr::policy::dl::ModuleFactory>(m, "ModuleFactory")
        .def_static("create_empty", &runir::kr::policy::dl::ModuleFactory::create_empty, "repository"_a)
        .def_static(
            "create",
            [](runir::kr::policy::dl::ModuleSpecification specification,
               const tyr::formalism::PlanningDomain& domain,
               runir::kr::policy::Repository& repository)
            { return runir::kr::policy::dl::ModuleFactory::create(specification, domain.domain(), repository); },
            "specification"_a,
            "domain"_a,
            "repository"_a)
        .def_static("create_empty_description", &runir::kr::policy::dl::ModuleFactory::create_empty_description)
        .def_static("create_description", &runir::kr::policy::dl::ModuleFactory::create_description, "specification"_a)
        .def_static(
            "create_bonet_et_al_icaps2024_modules",
            [](const tyr::formalism::PlanningDomain& domain, runir::kr::policy::Repository& repository)
            { return runir::kr::policy::dl::ModuleFactory::create_bonet_et_al_icaps2024_modules(domain.domain(), repository); },
            "domain"_a,
            "repository"_a)
        .def_static("create_bonet_et_al_icaps2024_descriptions", &runir::kr::policy::dl::ModuleFactory::create_bonet_et_al_icaps2024_descriptions)
        .def_static("create_bonet_et_al_icaps2024_program_description",
                    &runir::kr::policy::dl::ModuleFactory::create_bonet_et_al_icaps2024_program_description)
        .def_static(
            "create_bonet_et_al_icaps2024_program",
            [](const tyr::formalism::PlanningDomain& domain, runir::kr::policy::Repository& repository)
            { return runir::kr::policy::dl::ModuleFactory::create_bonet_et_al_icaps2024_program(domain.domain(), repository); },
            "domain"_a,
            "repository"_a)
        .def_static(
            "create_on_bonet_et_al_icaps2024",
            [](const tyr::formalism::PlanningDomain& domain, runir::kr::policy::Repository& repository)
            { return runir::kr::policy::dl::ModuleFactory::create_on_bonet_et_al_icaps2024(domain.domain(), repository); },
            "domain"_a,
            "repository"_a)
        .def_static(
            "create_on_table_bonet_et_al_icaps2024",
            [](const tyr::formalism::PlanningDomain& domain, runir::kr::policy::Repository& repository)
            { return runir::kr::policy::dl::ModuleFactory::create_on_table_bonet_et_al_icaps2024(domain.domain(), repository); },
            "domain"_a,
            "repository"_a)
        .def_static(
            "create_tower_bonet_et_al_icaps2024",
            [](const tyr::formalism::PlanningDomain& domain, runir::kr::policy::Repository& repository)
            { return runir::kr::policy::dl::ModuleFactory::create_tower_bonet_et_al_icaps2024(domain.domain(), repository); },
            "domain"_a,
            "repository"_a)
        .def_static(
            "create_blocks_bonet_et_al_icaps2024",
            [](const tyr::formalism::PlanningDomain& domain, runir::kr::policy::Repository& repository)
            { return runir::kr::policy::dl::ModuleFactory::create_blocks_bonet_et_al_icaps2024(domain.domain(), repository); },
            "domain"_a,
            "repository"_a)
        .def_static("create_on_bonet_et_al_icaps2024_description", &runir::kr::policy::dl::ModuleFactory::create_on_bonet_et_al_icaps2024_description)
        .def_static("create_on_table_bonet_et_al_icaps2024_description",
                    &runir::kr::policy::dl::ModuleFactory::create_on_table_bonet_et_al_icaps2024_description)
        .def_static("create_tower_bonet_et_al_icaps2024_description", &runir::kr::policy::dl::ModuleFactory::create_tower_bonet_et_al_icaps2024_description)
        .def_static("create_blocks_bonet_et_al_icaps2024_description", &runir::kr::policy::dl::ModuleFactory::create_blocks_bonet_et_al_icaps2024_description)
        .def_static(
            "create_gripper_france_et_al_aaai2021",
            [](const tyr::formalism::PlanningDomain& domain, runir::kr::policy::Repository& repository)
            { return runir::kr::policy::dl::ModuleFactory::create_gripper_france_et_al_aaai2021(domain.domain(), repository); },
            "domain"_a,
            "repository"_a)
        .def_static("create_gripper_france_et_al_aaai2021_description", &runir::kr::policy::dl::ModuleFactory::create_gripper_france_et_al_aaai2021_description)
        .def_static(
            "create_blocks3ops_france_et_al_aaai2021",
            [](const tyr::formalism::PlanningDomain& domain, runir::kr::policy::Repository& repository)
            { return runir::kr::policy::dl::ModuleFactory::create_blocks3ops_france_et_al_aaai2021(domain.domain(), repository); },
            "domain"_a,
            "repository"_a)
        .def_static("create_blocks3ops_france_et_al_aaai2021_description", &runir::kr::policy::dl::ModuleFactory::create_blocks3ops_france_et_al_aaai2021_description)
        .def_static(
            "create_spanner_france_et_al_aaai2021",
            [](const tyr::formalism::PlanningDomain& domain, runir::kr::policy::Repository& repository)
            { return runir::kr::policy::dl::ModuleFactory::create_spanner_france_et_al_aaai2021(domain.domain(), repository); },
            "domain"_a,
            "repository"_a)
        .def_static("create_spanner_france_et_al_aaai2021_description", &runir::kr::policy::dl::ModuleFactory::create_spanner_france_et_al_aaai2021_description)
        .def_static(
            "create_delivery_france_et_al_aaai2021",
            [](const tyr::formalism::PlanningDomain& domain, runir::kr::policy::Repository& repository)
            { return runir::kr::policy::dl::ModuleFactory::create_delivery_france_et_al_aaai2021(domain.domain(), repository); },
            "domain"_a,
            "repository"_a)
        .def_static("create_delivery_france_et_al_aaai2021_description", &runir::kr::policy::dl::ModuleFactory::create_delivery_france_et_al_aaai2021_description);
}

}  // namespace runir::kr::policy::dl
