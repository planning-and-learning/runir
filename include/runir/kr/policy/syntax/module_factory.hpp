// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_MODULE_FACTORY_HPP_
#define RUNIR_KR_POLICY_SYNTAX_MODULE_FACTORY_HPP_

#include "runir/kr/policy/declarations.hpp"

#include <cstdint>
#include <string>
#include <tyr/formalism/planning/declarations.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::policy
{

enum class ModuleSpecification : std::uint8_t
{
    ON_BONET_ET_AL_ICAPS2024,
    ON_TABLE_BONET_ET_AL_ICAPS2024,
    TOWER_BONET_ET_AL_ICAPS2024,
    BLOCKS_BONET_ET_AL_ICAPS2024,
    GRIPPER_FRANCE_ET_AL_AAAI2021,
    BLOCKS3OPS_FRANCE_ET_AL_AAAI2021,
    SPANNER_FRANCE_ET_AL_AAAI2021,
    DELIVERY_FRANCE_ET_AL_AAAI2021,
};

class ModuleFactory
{
public:
    static ModuleView create_empty(Repository& repository);
    static ModuleView create(ModuleSpecification specification, tyr::formalism::DomainView domain, Repository& repository);

    static std::string create_empty_description();
    static std::string create_description(ModuleSpecification specification);

    static urd::Store<urd::sequence<ModuleView>> create_bonet_et_al_icaps2024_modules(tyr::formalism::DomainView domain, Repository& repository);
    static urd::Store<urd::sequence<std::string>> create_bonet_et_al_icaps2024_descriptions();
    static std::string create_bonet_et_al_icaps2024_program_description();
    static ProgramView create_bonet_et_al_icaps2024_program(tyr::formalism::DomainView domain, Repository& repository);

    static ModuleView create_on_bonet_et_al_icaps2024(tyr::formalism::DomainView domain, Repository& repository);
    static ModuleView create_on_table_bonet_et_al_icaps2024(tyr::formalism::DomainView domain, Repository& repository);
    static ModuleView create_tower_bonet_et_al_icaps2024(tyr::formalism::DomainView domain, Repository& repository);
    static ModuleView create_blocks_bonet_et_al_icaps2024(tyr::formalism::DomainView domain, Repository& repository);

    static std::string create_on_bonet_et_al_icaps2024_description();
    static std::string create_on_table_bonet_et_al_icaps2024_description();
    static std::string create_tower_bonet_et_al_icaps2024_description();
    static std::string create_blocks_bonet_et_al_icaps2024_description();

    /// France et al. (AAAI 2021)'s policy sketches: one memory state, each rule a policy rule from it to itself.
    static ModuleView create_gripper_france_et_al_aaai2021(tyr::formalism::DomainView domain, Repository& repository);
    static ModuleView create_blocks3ops_france_et_al_aaai2021(tyr::formalism::DomainView domain, Repository& repository);
    static ModuleView create_spanner_france_et_al_aaai2021(tyr::formalism::DomainView domain, Repository& repository);
    static ModuleView create_delivery_france_et_al_aaai2021(tyr::formalism::DomainView domain, Repository& repository);

    static std::string create_gripper_france_et_al_aaai2021_description();
    static std::string create_blocks3ops_france_et_al_aaai2021_description();
    static std::string create_spanner_france_et_al_aaai2021_description();
    static std::string create_delivery_france_et_al_aaai2021_description();
};

}  // namespace runir::kr::policy

#endif
