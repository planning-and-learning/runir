// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/syntax/module_factory.hpp"

#include "runir/kr/policy/syntax/canonicalization.hpp"
#include "runir/kr/policy/syntax/parser.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <fmt/format.h>
#include <stdexcept>
#include <string>
#include <tyr/formalism/repository.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::policy
{

ModuleView ModuleFactory::create_empty(Repository& repository)
{
    auto builder = runir::kr::policy::Builder {};
    auto entry_data = runir::kr::policy::checkout<policy::MemoryState>(builder);
    entry_data->name = "m0";
    const auto entry = repository.insert(*entry_data, builder).first;

    auto symbol_data = runir::kr::policy::checkout<policy::ModuleSymbol>(builder);
    symbol_data->name = "empty";
    const auto symbol = repository.insert(*symbol_data, builder).first;
    auto data = runir::kr::policy::checkout<Module>(builder);
    data->symbol = symbol;
    data->entry_memory_state = entry;
    urd::append(data->memory_states, entry);
    return repository.insert(*data, builder).first;
}

ModuleView ModuleFactory::create(ModuleSpecification specification, tyr::formalism::DomainView domain, Repository& repository)
{ return parse_module(create_description(specification), domain, repository); }

std::string ModuleFactory::create_empty_description()
{
    return R"RUNIR((:module
    (:symbol empty)
    (:arguments)
    (:registers)
    (:entry m0)
    (:memory m0)
    (:features)
    (:rules)
))RUNIR";
}

std::string ModuleFactory::create_description(ModuleSpecification specification)
{
    switch (specification)
    {
        case ModuleSpecification::ON_BONET_ET_AL_ICAPS2024:
            return create_on_bonet_et_al_icaps2024_description();
        case ModuleSpecification::ON_TABLE_BONET_ET_AL_ICAPS2024:
            return create_on_table_bonet_et_al_icaps2024_description();
        case ModuleSpecification::TOWER_BONET_ET_AL_ICAPS2024:
            return create_tower_bonet_et_al_icaps2024_description();
        case ModuleSpecification::BLOCKS_BONET_ET_AL_ICAPS2024:
            return create_blocks_bonet_et_al_icaps2024_description();
        case ModuleSpecification::GRIPPER_FRANCE_ET_AL_AAAI2021:
            return create_gripper_france_et_al_aaai2021_description();
        case ModuleSpecification::BLOCKS3OPS_FRANCE_ET_AL_AAAI2021:
            return create_blocks3ops_france_et_al_aaai2021_description();
        case ModuleSpecification::SPANNER_FRANCE_ET_AL_AAAI2021:
            return create_spanner_france_et_al_aaai2021_description();
        case ModuleSpecification::DELIVERY_FRANCE_ET_AL_AAAI2021:
            return create_delivery_france_et_al_aaai2021_description();
    }

    throw std::runtime_error(fmt::format("Unknown module specification: {}.", static_cast<int>(specification)));
}

urd::Store<urd::sequence<ModuleView>> ModuleFactory::create_bonet_et_al_icaps2024_modules(tyr::formalism::DomainView domain, Repository& repository)
{ return parse_modules(create_bonet_et_al_icaps2024_descriptions(), domain, repository); }

urd::Store<urd::sequence<std::string>> ModuleFactory::create_bonet_et_al_icaps2024_descriptions()
{
    return {
        create_on_bonet_et_al_icaps2024_description(),
        create_on_table_bonet_et_al_icaps2024_description(),
        create_tower_bonet_et_al_icaps2024_description(),
        create_blocks_bonet_et_al_icaps2024_description(),
    };
}

std::string ModuleFactory::create_bonet_et_al_icaps2024_program_description()
{
    return R"RUNIR((:program
    (:entry root)
    (:module
        (:symbol root)
        (:arguments)
        (:registers)
        (:entry m0)
        (:memory m0 m1)
        (:features
            (:role
                (:symbol O)
                (:expression
                    (r_atomic_goal "on" true)
                )
            )
        )
        (:rules
            (:rule
                (:symbol auto1)
                (:expression
                    (:source-memory m0)
                    (:target-memory m1)
                    (:call
                        (:conditions)
                        (:callee blocks)
                        (:arguments O)
                        (:effects)
                    )
                )
            )
        )
    )
    (:module
        (:symbol blocks)
        (:arguments
            (:role O)
        )
        (:registers
            (:concept r0)
        )
        (:entry m0)
        (:memory m0 m1)
        (:features
            (:concept
                (:symbol L_load)
                (:expression
                    (c_and
                        (c_all
                            (r_transitive_closure
                                (r_atomic_state "on")
                            )
                            (c_same_as
                                (r_argument O)
                                (r_atomic_state "on")
                            )
                        )
                        (c_not
                            (c_same_as
                                (r_argument O)
                                (r_atomic_state "on")
                            )
                        )
                    )
                )
            )
            (:numerical
                (:symbol L)
                (:expression
                    (n_count
                        (c_and
                            (c_all
                                (r_transitive_closure
                                    (r_atomic_state "on")
                                )
                                (c_same_as
                                    (r_argument O)
                                    (r_atomic_state "on")
                                )
                            )
                            (c_not
                                (c_same_as
                                    (r_argument O)
                                    (r_atomic_state "on")
                                )
                            )
                        )
                    )
                )
            )
            (:role
                (:symbol O_arg)
                (:expression
                    (r_argument O)
                )
            )
            (:concept
                (:symbol R0)
                (:expression
                    (c_register r0)
                )
            )
        )
        (:rules
            (:rule
                (:symbol auto43)
                (:expression
                    (:source-memory m0)
                    (:target-memory m1)
                    (:load
                        (:conditions
                            (greater_zero L)
                        )
                        (:concept L_load)
                        (:register
                            (:concept r0)
                        )
                    )
                )
            )
            (:rule
                (:symbol auto45)
                (:expression
                    (:source-memory m1)
                    (:target-memory m0)
                    (:call
                        (:conditions)
                        (:callee tower)
                        (:arguments O_arg R0)
                        (:effects)
                    )
                )
            )
        )
    )
    (:module
        (:symbol tower)
        (:arguments
            (:concept X)
            (:role O)
        )
        (:registers
            (:concept r0)
        )
        (:entry m0)
        (:memory m0 m1 m2 m3)
        (:features
            (:concept
                (:symbol X)
                (:expression
                    (c_argument X)
                )
            )
            (:numerical
                (:symbol X_count)
                (:expression
                    (n_count
                        (c_argument X)
                    )
                )
            )
            (:concept
                (:symbol W)
                (:expression
                    (c_some
                        (r_inverse
                            (r_argument O)
                        )
                        (c_register r0)
                    )
                )
            )
            (:numerical
                (:symbol W_count)
                (:expression
                    (n_count
                        (c_some
                            (r_inverse
                                (r_argument O)
                            )
                            (c_register r0)
                        )
                    )
                )
            )
            (:concept
                (:symbol M)
                (:expression
                    (c_some
                        (r_argument O)
                        (c_register r0)
                    )
                )
            )
            (:numerical
                (:symbol M_count)
                (:expression
                    (n_count
                        (c_some
                            (r_argument O)
                            (c_register r0)
                        )
                    )
                )
            )
            (:concept
                (:symbol R0)
                (:expression
                    (c_register r0)
                )
            )
            (:role
                (:symbol O_arg)
                (:expression
                    (r_argument O)
                )
            )
        )
        (:rules
            (:rule
                (:symbol auto38)
                (:expression
                    (:source-memory m0)
                    (:target-memory m1)
                    (:load
                        (:conditions
                            (greater_zero X_count)
                        )
                        (:concept X)
                        (:register
                            (:concept r0)
                        )
                    )
                )
            )
            (:rule
                (:symbol auto40)
                (:expression
                    (:source-memory m1)
                    (:target-memory m2)
                    (:call
                        (:conditions
                            (equal_zero W_count)
                        )
                        (:callee on-table)
                        (:arguments R0)
                        (:effects)
                    )
                )
            )
            (:rule
                (:symbol auto41)
                (:expression
                    (:source-memory m1)
                    (:target-memory m2)
                    (:call
                        (:conditions
                            (greater_zero W_count)
                        )
                        (:callee on)
                        (:arguments R0 W)
                        (:effects)
                    )
                )
            )
            (:rule
                (:symbol auto42)
                (:expression
                    (:source-memory m2)
                    (:target-memory m3)
                    (:call
                        (:conditions
                            (greater_zero M_count)
                        )
                        (:callee tower)
                        (:arguments O_arg M)
                        (:effects)
                    )
                )
            )
        )
    )
    (:module
        (:symbol on-table)
        (:arguments
            (:concept X)
        )
        (:registers)
        (:entry m0)
        (:memory m0 m1 m2)
        (:features
            (:concept
                (:symbol DO_on_table_1)
                (:expression
                    (c_argument X)
                )
            )
            (:concept
                (:symbol DO_on_table_2)
                (:expression
                    (c_top)
                )
            )
            (:concept
                (:symbol DO_on_table_3)
                (:expression
                    (c_argument X)
                )
            )
            (:boolean
                (:symbol H)
                (:expression
                    (b_nonempty
                        (c_atomic_state "holding")
                    )
                )
            )
            (:boolean
                (:symbol Tx)
                (:expression
                    (b_nonempty
                        (c_and
                            (c_argument X)
                            (c_atomic_state "on-table")
                        )
                    )
                )
            )
        )
        (:rules
            (:rule
                (:symbol auto32)
                (:expression
                    (:source-memory m0)
                    (:target-memory m1)
                    (:do
                        (:conditions
                            (negative H)
                            (negative Tx)
                        )
                        (:action "unstack")
                        (:arguments DO_on_table_1 DO_on_table_2)
                        (:effects)
                    )
                )
            )
            (:rule
                (:symbol auto34)
                (:expression
                    (:source-memory m0)
                    (:target-memory m1)
                    (:control
                        (:conditions
                            (positive H)
                        )
                    )
                )
            )
            (:rule
                (:symbol auto30)
                (:expression
                    (:source-memory m0)
                    (:target-memory m2)
                    (:control
                        (:conditions
                            (positive Tx)
                        )
                    )
                )
            )
            (:rule
                (:symbol auto36)
                (:expression
                    (:source-memory m1)
                    (:target-memory m2)
                    (:do
                        (:conditions)
                        (:action "putdown")
                        (:arguments DO_on_table_3)
                        (:effects)
                    )
                )
            )
        )
    )
    (:module
        (:symbol on)
        (:arguments
            (:concept X)
            (:concept Y)
        )
        (:registers
            (:concept r0)
            (:concept r1)
        )
        (:entry m0)
        (:memory m0 m1 m2 m3 m4 m5 m6 m7 m8)
        (:features
            (:numerical
                (:symbol N)
                (:expression
                    (n_count
                        (c_and
                            (c_or
                                (c_argument X)
                                (c_argument Y)
                            )
                            (c_not
                                (c_atomic_state "clear")
                            )
                        )
                    )
                )
            )
            (:numerical
                (:symbol T0)
                (:expression
                    (n_count
                        (c_some
                            (r_inverse
                                (r_atomic_state "on")
                            )
                            (c_register r0)
                        )
                    )
                )
            )
            (:numerical
                (:symbol T1)
                (:expression
                    (n_count
                        (c_some
                            (r_inverse
                                (r_atomic_state "on")
                            )
                            (c_register r1)
                        )
                    )
                )
            )
            (:concept
                (:symbol N_load)
                (:expression
                    (c_and
                        (c_or
                            (c_argument X)
                            (c_argument Y)
                        )
                        (c_not
                            (c_atomic_state "clear")
                        )
                    )
                )
            )
            (:concept
                (:symbol T0_load)
                (:expression
                    (c_some
                        (r_inverse
                            (r_atomic_state "on")
                        )
                        (c_register r0)
                    )
                )
            )
            (:concept
                (:symbol T1_load)
                (:expression
                    (c_some
                        (r_inverse
                            (r_atomic_state "on")
                        )
                        (c_register r1)
                    )
                )
            )
            (:concept
                (:symbol DO_on_1)
                (:expression
                    (c_top)
                )
            )
            (:concept
                (:symbol DO_on_2)
                (:expression
                    (c_register r1)
                )
            )
            (:concept
                (:symbol DO_on_3)
                (:expression
                    (c_top)
                )
            )
            (:concept
                (:symbol DO_on_4)
                (:expression
                    (c_register r1)
                )
            )
            (:concept
                (:symbol DO_on_5)
                (:expression
                    (c_argument X)
                )
            )
            (:concept
                (:symbol DO_on_6)
                (:expression
                    (c_argument X)
                )
            )
            (:concept
                (:symbol DO_on_7)
                (:expression
                    (c_top)
                )
            )
            (:concept
                (:symbol DO_on_8)
                (:expression
                    (c_argument X)
                )
            )
            (:concept
                (:symbol DO_on_9)
                (:expression
                    (c_argument Y)
                )
            )
            (:boolean
                (:symbol H)
                (:expression
                    (b_nonempty
                        (c_atomic_state "holding")
                    )
                )
            )
            (:boolean
                (:symbol Tx)
                (:expression
                    (b_nonempty
                        (c_and
                            (c_argument X)
                            (c_atomic_state "on-table")
                        )
                    )
                )
            )
        )
        (:rules
            (:rule
                (:symbol auto6)
                (:expression
                    (:source-memory m0)
                    (:target-memory m1)
                    (:load
                        (:conditions
                            (negative H)
                            (greater_zero N)
                        )
                        (:concept N_load)
                        (:register
                            (:concept r0)
                        )
                    )
                )
            )
            (:rule
                (:symbol auto2)
                (:expression
                    (:source-memory m0)
                    (:target-memory m4)
                    (:control
                        (:conditions
                            (positive H)
                        )
                    )
                )
            )
            (:rule
                (:symbol auto4)
                (:expression
                    (:source-memory m0)
                    (:target-memory m7)
                    (:control
                        (:conditions
                            (negative H)
                            (equal_zero N)
                        )
                    )
                )
            )
            (:rule
                (:symbol auto8)
                (:expression
                    (:source-memory m1)
                    (:target-memory m2)
                    (:load
                        (:conditions
                            (greater_zero T0)
                        )
                        (:concept T0_load)
                        (:register
                            (:concept r1)
                        )
                    )
                )
            )
            (:rule
                (:symbol auto10)
                (:expression
                    (:source-memory m2)
                    (:target-memory m2)
                    (:load
                        (:conditions
                            (greater_zero T1)
                        )
                        (:concept T1_load)
                        (:register
                            (:concept r1)
                        )
                    )
                )
            )
            (:rule
                (:symbol auto12)
                (:expression
                    (:source-memory m2)
                    (:target-memory m5)
                    (:control
                        (:conditions
                            (equal_zero T1)
                        )
                    )
                )
            )
            (:rule
                (:symbol auto16)
                (:expression
                    (:source-memory m3)
                    (:target-memory m0)
                    (:control
                        (:conditions
                            (equal_zero T0)
                        )
                    )
                )
            )
            (:rule
                (:symbol auto14)
                (:expression
                    (:source-memory m3)
                    (:target-memory m1)
                    (:control
                        (:conditions
                            (greater_zero T0)
                        )
                    )
                )
            )
            (:rule
                (:symbol auto18)
                (:expression
                    (:source-memory m4)
                    (:target-memory m0)
                    (:do
                        (:conditions)
                        (:action "putdown")
                        (:arguments DO_on_1)
                        (:effects)
                    )
                )
            )
            (:rule
                (:symbol auto20)
                (:expression
                    (:source-memory m5)
                    (:target-memory m6)
                    (:do
                        (:conditions)
                        (:action "unstack")
                        (:arguments DO_on_2 DO_on_3)
                        (:effects)
                    )
                )
            )
            (:rule
                (:symbol auto22)
                (:expression
                    (:source-memory m6)
                    (:target-memory m3)
                    (:do
                        (:conditions)
                        (:action "putdown")
                        (:arguments DO_on_4)
                        (:effects)
                    )
                )
            )
            (:rule
                (:symbol auto24)
                (:expression
                    (:source-memory m7)
                    (:target-memory m8)
                    (:do
                        (:conditions
                            (positive Tx)
                        )
                        (:action "pickup")
                        (:arguments DO_on_5)
                        (:effects)
                    )
                )
            )
            (:rule
                (:symbol auto26)
                (:expression
                    (:source-memory m7)
                    (:target-memory m8)
                    (:do
                        (:conditions
                            (negative Tx)
                        )
                        (:action "unstack")
                        (:arguments DO_on_6 DO_on_7)
                        (:effects)
                    )
                )
            )
            (:rule
                (:symbol auto28)
                (:expression
                    (:source-memory m8)
                    (:target-memory m8)
                    (:do
                        (:conditions)
                        (:action "stack")
                        (:arguments DO_on_8 DO_on_9)
                        (:effects)
                    )
                )
            )
        )
    )
))RUNIR";
}

ProgramView ModuleFactory::create_bonet_et_al_icaps2024_program(tyr::formalism::DomainView domain, Repository& repository)
{ return parse_program(create_bonet_et_al_icaps2024_program_description(), domain, repository); }

ModuleView ModuleFactory::create_on_bonet_et_al_icaps2024(tyr::formalism::DomainView domain, Repository& repository)
{ return parse_module(create_on_bonet_et_al_icaps2024_description(), domain, repository); }

ModuleView ModuleFactory::create_on_table_bonet_et_al_icaps2024(tyr::formalism::DomainView domain, Repository& repository)
{ return parse_module(create_on_table_bonet_et_al_icaps2024_description(), domain, repository); }

ModuleView ModuleFactory::create_tower_bonet_et_al_icaps2024(tyr::formalism::DomainView domain, Repository& repository)
{ return parse_module(create_tower_bonet_et_al_icaps2024_description(), domain, repository); }

ModuleView ModuleFactory::create_blocks_bonet_et_al_icaps2024(tyr::formalism::DomainView domain, Repository& repository)
{ return parse_module(create_blocks_bonet_et_al_icaps2024_description(), domain, repository); }

std::string ModuleFactory::create_on_bonet_et_al_icaps2024_description()
{
    return R"RUNIR((:module
    (:symbol on)
    (:arguments
        (:concept X)
        (:concept Y)
    )
    (:registers
        (:concept r0)
        (:concept r1)
    )
    (:entry m0)
    (:memory m0 m1 m2 m3 m4 m5 m6 m7 m8)
    (:features
        (:numerical
            (:symbol N)
            (:expression
                (n_count
                    (c_and
                        (c_or
                            (c_argument X)
                            (c_argument Y)
                        )
                        (c_not
                            (c_atomic_state "clear")
                        )
                    )
                )
            )
        )
        (:numerical
            (:symbol T0)
            (:expression
                (n_count
                    (c_some
                        (r_inverse
                            (r_atomic_state "on")
                        )
                        (c_register r0)
                    )
                )
            )
        )
        (:numerical
            (:symbol T1)
            (:expression
                (n_count
                    (c_some
                        (r_inverse
                            (r_atomic_state "on")
                        )
                        (c_register r1)
                    )
                )
            )
        )
        (:concept
            (:symbol N_load)
            (:expression
                (c_and
                    (c_or
                        (c_argument X)
                        (c_argument Y)
                    )
                    (c_not
                        (c_atomic_state "clear")
                    )
                )
            )
        )
        (:concept
            (:symbol T0_load)
            (:expression
                (c_some
                    (r_inverse
                        (r_atomic_state "on")
                    )
                    (c_register r0)
                )
            )
        )
        (:concept
            (:symbol T1_load)
            (:expression
                (c_some
                    (r_inverse
                        (r_atomic_state "on")
                    )
                    (c_register r1)
                )
            )
        )
        (:concept
            (:symbol DO_on_1)
            (:expression
                (c_top)
            )
        )
        (:concept
            (:symbol DO_on_2)
            (:expression
                (c_register r1)
            )
        )
        (:concept
            (:symbol DO_on_3)
            (:expression
                (c_top)
            )
        )
        (:concept
            (:symbol DO_on_4)
            (:expression
                (c_register r1)
            )
        )
        (:concept
            (:symbol DO_on_5)
            (:expression
                (c_argument X)
            )
        )
        (:concept
            (:symbol DO_on_6)
            (:expression
                (c_argument X)
            )
        )
        (:concept
            (:symbol DO_on_7)
            (:expression
                (c_top)
            )
        )
        (:concept
            (:symbol DO_on_8)
            (:expression
                (c_argument X)
            )
        )
        (:concept
            (:symbol DO_on_9)
            (:expression
                (c_argument Y)
            )
        )
        (:boolean
            (:symbol H)
            (:expression
                (b_nonempty
                    (c_atomic_state "holding")
                )
            )
        )
        (:boolean
            (:symbol Tx)
            (:expression
                (b_nonempty
                    (c_and
                        (c_argument X)
                        (c_atomic_state "on-table")
                    )
                )
            )
        )
    )
    (:rules
        (:rule
            (:symbol auto6)
            (:expression
                (:source-memory m0)
                (:target-memory m1)
                (:load
                    (:conditions
                        (negative H)
                        (greater_zero N)
                    )
                    (:concept N_load)
                    (:register
                        (:concept r0)
                    )
                )
            )
        )
        (:rule
            (:symbol auto2)
            (:expression
                (:source-memory m0)
                (:target-memory m4)
                (:control
                    (:conditions
                        (positive H)
                    )
                )
            )
        )
        (:rule
            (:symbol auto4)
            (:expression
                (:source-memory m0)
                (:target-memory m7)
                (:control
                    (:conditions
                        (negative H)
                        (equal_zero N)
                    )
                )
            )
        )
        (:rule
            (:symbol auto8)
            (:expression
                (:source-memory m1)
                (:target-memory m2)
                (:load
                    (:conditions
                        (greater_zero T0)
                    )
                    (:concept T0_load)
                    (:register
                        (:concept r1)
                    )
                )
            )
        )
        (:rule
            (:symbol auto10)
            (:expression
                (:source-memory m2)
                (:target-memory m2)
                (:load
                    (:conditions
                        (greater_zero T1)
                    )
                    (:concept T1_load)
                    (:register
                        (:concept r1)
                    )
                )
            )
        )
        (:rule
            (:symbol auto12)
            (:expression
                (:source-memory m2)
                (:target-memory m5)
                (:control
                    (:conditions
                        (equal_zero T1)
                    )
                )
            )
        )
        (:rule
            (:symbol auto16)
            (:expression
                (:source-memory m3)
                (:target-memory m0)
                (:control
                    (:conditions
                        (equal_zero T0)
                    )
                )
            )
        )
        (:rule
            (:symbol auto14)
            (:expression
                (:source-memory m3)
                (:target-memory m1)
                (:control
                    (:conditions
                        (greater_zero T0)
                    )
                )
            )
        )
        (:rule
            (:symbol auto18)
            (:expression
                (:source-memory m4)
                (:target-memory m0)
                (:do
                    (:conditions)
                    (:action "putdown")
                    (:arguments DO_on_1)
                    (:effects)
                )
            )
        )
        (:rule
            (:symbol auto20)
            (:expression
                (:source-memory m5)
                (:target-memory m6)
                (:do
                    (:conditions)
                    (:action "unstack")
                    (:arguments DO_on_2 DO_on_3)
                    (:effects)
                )
            )
        )
        (:rule
            (:symbol auto22)
            (:expression
                (:source-memory m6)
                (:target-memory m3)
                (:do
                    (:conditions)
                    (:action "putdown")
                    (:arguments DO_on_4)
                    (:effects)
                )
            )
        )
        (:rule
            (:symbol auto24)
            (:expression
                (:source-memory m7)
                (:target-memory m8)
                (:do
                    (:conditions
                        (positive Tx)
                    )
                    (:action "pickup")
                    (:arguments DO_on_5)
                    (:effects)
                )
            )
        )
        (:rule
            (:symbol auto26)
            (:expression
                (:source-memory m7)
                (:target-memory m8)
                (:do
                    (:conditions
                        (negative Tx)
                    )
                    (:action "unstack")
                    (:arguments DO_on_6 DO_on_7)
                    (:effects)
                )
            )
        )
        (:rule
            (:symbol auto28)
            (:expression
                (:source-memory m8)
                (:target-memory m8)
                (:do
                    (:conditions)
                    (:action "stack")
                    (:arguments DO_on_8 DO_on_9)
                    (:effects)
                )
            )
        )
    )
))RUNIR";
}

std::string ModuleFactory::create_on_table_bonet_et_al_icaps2024_description()
{
    return R"RUNIR((:module
    (:symbol on-table)
    (:arguments
        (:concept X)
    )
    (:registers)
    (:entry m0)
    (:memory m0 m1 m2)
    (:features
        (:concept
            (:symbol DO_on_table_1)
            (:expression
                (c_argument X)
            )
        )
        (:concept
            (:symbol DO_on_table_2)
            (:expression
                (c_top)
            )
        )
        (:concept
            (:symbol DO_on_table_3)
            (:expression
                (c_argument X)
            )
        )
        (:boolean
            (:symbol H)
            (:expression
                (b_nonempty
                    (c_atomic_state "holding")
                )
            )
        )
        (:boolean
            (:symbol Tx)
            (:expression
                (b_nonempty
                    (c_and
                        (c_argument X)
                        (c_atomic_state "on-table")
                    )
                )
            )
        )
    )
    (:rules
        (:rule
            (:symbol auto32)
            (:expression
                (:source-memory m0)
                (:target-memory m1)
                (:do
                    (:conditions
                        (negative H)
                        (negative Tx)
                    )
                    (:action "unstack")
                    (:arguments DO_on_table_1 DO_on_table_2)
                    (:effects)
                )
            )
        )
        (:rule
            (:symbol auto34)
            (:expression
                (:source-memory m0)
                (:target-memory m1)
                (:control
                    (:conditions
                        (positive H)
                    )
                )
            )
        )
        (:rule
            (:symbol auto30)
            (:expression
                (:source-memory m0)
                (:target-memory m2)
                (:control
                    (:conditions
                        (positive Tx)
                    )
                )
            )
        )
        (:rule
            (:symbol auto36)
            (:expression
                (:source-memory m1)
                (:target-memory m2)
                (:do
                    (:conditions)
                    (:action "putdown")
                    (:arguments DO_on_table_3)
                    (:effects)
                )
            )
        )
    )
))RUNIR";
}

std::string ModuleFactory::create_tower_bonet_et_al_icaps2024_description()
{
    return R"RUNIR((:module
    (:symbol tower)
    (:arguments
        (:concept X)
        (:role O)
    )
    (:registers
        (:concept r0)
    )
    (:entry m0)
    (:memory m0 m1 m2 m3)
    (:features
        (:concept
            (:symbol X)
            (:expression
                (c_argument X)
            )
        )
        (:numerical
            (:symbol X_count)
            (:expression
                (n_count
                    (c_argument X)
                )
            )
        )
        (:concept
            (:symbol W)
            (:expression
                (c_some
                    (r_inverse
                        (r_argument O)
                    )
                    (c_register r0)
                )
            )
        )
        (:numerical
            (:symbol W_count)
            (:expression
                (n_count
                    (c_some
                        (r_inverse
                            (r_argument O)
                        )
                        (c_register r0)
                    )
                )
            )
        )
        (:concept
            (:symbol M)
            (:expression
                (c_some
                    (r_argument O)
                    (c_register r0)
                )
            )
        )
        (:numerical
            (:symbol M_count)
            (:expression
                (n_count
                    (c_some
                        (r_argument O)
                        (c_register r0)
                    )
                )
            )
        )
        (:concept
            (:symbol R0)
            (:expression
                (c_register r0)
            )
        )
        (:role
            (:symbol O_arg)
            (:expression
                (r_argument O)
            )
        )
    )
    (:rules
        (:rule
            (:symbol auto38)
            (:expression
                (:source-memory m0)
                (:target-memory m1)
                (:load
                    (:conditions
                        (greater_zero X_count)
                    )
                    (:concept X)
                    (:register
                        (:concept r0)
                    )
                )
            )
        )
        (:rule
            (:symbol auto40)
            (:expression
                (:source-memory m1)
                (:target-memory m2)
                (:call
                    (:conditions
                        (equal_zero W_count)
                    )
                    (:callee on-table)
                    (:arguments R0)
                    (:effects)
                )
            )
        )
        (:rule
            (:symbol auto41)
            (:expression
                (:source-memory m1)
                (:target-memory m2)
                (:call
                    (:conditions
                        (greater_zero W_count)
                    )
                    (:callee on)
                    (:arguments R0 W)
                    (:effects)
                )
            )
        )
        (:rule
            (:symbol auto42)
            (:expression
                (:source-memory m2)
                (:target-memory m3)
                (:call
                    (:conditions
                        (greater_zero M_count)
                    )
                    (:callee tower)
                    (:arguments O_arg M)
                    (:effects)
                )
            )
        )
    )
))RUNIR";
}

std::string ModuleFactory::create_blocks_bonet_et_al_icaps2024_description()
{
    return R"RUNIR((:module
    (:symbol blocks)
    (:arguments
        (:role O)
    )
    (:registers
        (:concept r0)
    )
    (:entry m0)
    (:memory m0 m1)
    (:features
        (:concept
            (:symbol L_load)
            (:expression
                (c_and
                    (c_all
                        (r_transitive_closure
                            (r_atomic_state "on")
                        )
                        (c_same_as
                            (r_argument O)
                            (r_atomic_state "on")
                        )
                    )
                    (c_not
                        (c_same_as
                            (r_argument O)
                            (r_atomic_state "on")
                        )
                    )
                )
            )
        )
        (:numerical
            (:symbol L)
            (:expression
                (n_count
                    (c_and
                        (c_all
                            (r_transitive_closure
                                (r_atomic_state "on")
                            )
                            (c_same_as
                                (r_argument O)
                                (r_atomic_state "on")
                            )
                        )
                        (c_not
                            (c_same_as
                                (r_argument O)
                                (r_atomic_state "on")
                            )
                        )
                    )
                )
            )
        )
        (:role
            (:symbol O_arg)
            (:expression
                (r_argument O)
            )
        )
        (:concept
            (:symbol R0)
            (:expression
                (c_register r0)
            )
        )
    )
    (:rules
        (:rule
            (:symbol auto43)
            (:expression
                (:source-memory m0)
                (:target-memory m1)
                (:load
                    (:conditions
                        (greater_zero L)
                    )
                    (:concept L_load)
                    (:register
                        (:concept r0)
                    )
                )
            )
        )
        (:rule
            (:symbol auto45)
            (:expression
                (:source-memory m1)
                (:target-memory m0)
                (:call
                    (:conditions)
                    (:callee tower)
                    (:arguments O_arg R0)
                    (:effects)
                )
            )
        )
    )
))RUNIR";
}

ModuleView ModuleFactory::create_gripper_france_et_al_aaai2021(tyr::formalism::DomainView domain, Repository& repository)
{ return parse_module(create_gripper_france_et_al_aaai2021_description(), domain, repository); }

std::string ModuleFactory::create_gripper_france_et_al_aaai2021_description()
{
    return R"RUNIR((:module
    (:symbol gripper)
    (:arguments)
    (:registers)
    (:entry m0)
    (:memory m0)
    (:features
        (:boolean
            (:symbol r_b)
            (:expression
                (b_nonempty
                    (c_some
                        (r_atomic_goal "at" true)
                        (c_atomic_state "at-robby")
                    )
                )
            )
        )
        (:numerical
            (:symbol c)
            (:expression
                (n_count
                    (c_some
                        (r_atomic_state "carry")
                        (c_top)
                    )
                )
            )
        )
        (:numerical
            (:symbol b)
            (:expression
                (n_count
                    (c_not
                        (c_same_as
                            (r_atomic_goal "at" true)
                            (r_atomic_state "at")
                        )
                    )
                )
            )
        )
    )
    (:rules
        (:rule
            (:symbol auto1)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (negative r_b)
                        (equal_zero c)
                        (greater_zero b)
                    )
                    (:effects
                        (unchanged r_b)
                        (increases c)
                        (unchanged b)
                    )
                )
            )
        )
        (:rule
            (:symbol auto2)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (equal_zero c)
                        (greater_zero b)
                        (positive r_b)
                    )
                    (:effects
                        (unchanged b)
                        (negative r_b)
                        (unchanged c)
                    )
                )
            )
        )
        (:rule
            (:symbol auto3)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (greater_zero b)
                        (positive r_b)
                        (greater_zero c)
                    )
                    (:effects
                        (unchanged r_b)
                        (decreases c)
                        (decreases b)
                    )
                )
            )
        )
        (:rule
            (:symbol auto4)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (negative r_b)
                        (greater_zero b)
                        (greater_zero c)
                    )
                    (:effects
                        (unchanged b)
                        (unchanged c)
                        (positive r_b)
                    )
                )
            )
        )
    )
))RUNIR";
}

ModuleView ModuleFactory::create_blocks3ops_france_et_al_aaai2021(tyr::formalism::DomainView domain, Repository& repository)
{ return parse_module(create_blocks3ops_france_et_al_aaai2021_description(), domain, repository); }

std::string ModuleFactory::create_blocks3ops_france_et_al_aaai2021_description()
{
    return R"RUNIR((:module
    (:symbol blocks3ops)
    (:arguments)
    (:registers)
    (:entry m0)
    (:memory m0)
    (:features
        (:numerical
            (:symbol c)
            (:expression
                (n_count
                    (c_atomic_state "clear")
                )
            )
        )
        (:numerical
            (:symbol t)
            (:expression
                (n_count
                    (c_not
                        (c_same_as
                            (r_atomic_state "on")
                            (r_atomic_goal "on" true)
                        )
                    )
                )
            )
        )
        (:numerical
            (:symbol bwp)
            (:expression
                (n_count
                    (c_all
                        (r_transitive_closure
                            (r_atomic_state "on")
                        )
                        (c_same_as
                            (r_atomic_state "on")
                            (r_atomic_goal "on" true)
                        )
                    )
                )
            )
        )
    )
    (:rules
        (:rule
            (:symbol auto5)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (greater_zero c)
                        (greater_zero t)
                    )
                    (:effects
                        (increases c)
                        (unchanged t)
                        (unchanged bwp)
                    )
                )
            )
        )
        (:rule
            (:symbol auto6)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (greater_zero c)
                        (greater_zero t)
                    )
                    (:effects
                        (increases c)
                        (increases bwp)
                    )
                )
            )
        )
        (:rule
            (:symbol auto7)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (greater_zero c)
                        (greater_zero t)
                    )
                    (:effects
                        (increases c)
                        (unchanged bwp)
                        (decreases t)
                    )
                )
            )
        )
        (:rule
            (:symbol auto8)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (greater_zero c)
                        (greater_zero t)
                    )
                    (:effects
                        (unchanged bwp)
                        (decreases t)
                        (decreases c)
                    )
                )
            )
        )
    )
))RUNIR";
}

ModuleView ModuleFactory::create_spanner_france_et_al_aaai2021(tyr::formalism::DomainView domain, Repository& repository)
{ return parse_module(create_spanner_france_et_al_aaai2021_description(), domain, repository); }

std::string ModuleFactory::create_spanner_france_et_al_aaai2021_description()
{
    return R"RUNIR((:module
    (:symbol spanner)
    (:arguments)
    (:registers)
    (:entry m0)
    (:memory m0)
    (:features
        (:boolean
            (:symbol e)
            (:expression
                (b_nonempty
                    (c_some
                        (r_atomic_state "at")
                        (c_all
                            (r_inverse
                                (r_atomic_state "at")
                            )
                            (c_atomic_state "man")
                        )
                    )
                )
            )
        )
        (:numerical
            (:symbol n)
            (:expression
                (n_count
                    (c_and
                        (c_not
                            (c_atomic_state "tightened")
                        )
                        (c_atomic_goal "tightened" true)
                    )
                )
            )
        )
        (:numerical
            (:symbol h)
            (:expression
                (n_count
                    (c_some
                        (r_atomic_state "at")
                        (c_top)
                    )
                )
            )
        )
    )
    (:rules
        (:rule
            (:symbol auto9)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (greater_zero n)
                        (greater_zero h)
                        (positive e)
                    )
                    (:effects
                        (unchanged n)
                        (unchanged h)
                    )
                )
            )
        )
        (:rule
            (:symbol auto10)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (greater_zero n)
                        (greater_zero h)
                        (negative e)
                    )
                    (:effects
                        (unchanged n)
                        (decreases h)
                    )
                )
            )
        )
        (:rule
            (:symbol auto11)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (greater_zero n)
                        (greater_zero h)
                        (negative e)
                    )
                    (:effects
                        (unchanged h)
                        (decreases n)
                        (unchanged e)
                    )
                )
            )
        )
    )
))RUNIR";
}

ModuleView ModuleFactory::create_delivery_france_et_al_aaai2021(tyr::formalism::DomainView domain, Repository& repository)
{ return parse_module(create_delivery_france_et_al_aaai2021_description(), domain, repository); }

std::string ModuleFactory::create_delivery_france_et_al_aaai2021_description()
{
    return R"RUNIR((:module
    (:symbol delivery)
    (:arguments)
    (:registers)
    (:entry m0)
    (:memory m0)
    (:features
        (:boolean
            (:symbol not_H)
            (:expression
                (b_nonempty
                    (c_atomic_state "empty")
                )
            )
        )
        (:numerical
            (:symbol u)
            (:expression
                (n_count
                    (c_not
                        (c_same_as
                            (r_atomic_goal "at" true)
                            (r_atomic_state "at")
                        )
                    )
                )
            )
        )
        (:numerical
            (:symbol p)
            (:expression
                (n_distance
                    (c_some
                        (r_inverse
                            (r_atomic_state "at")
                        )
                        (c_atomic_state "truck")
                    )
                    (r_atomic_state "adjacent")
                    (c_and
                        (c_some
                            (r_inverse
                                (r_atomic_state "at")
                            )
                            (c_atomic_state "package")
                        )
                        (c_all
                            (r_inverse
                                (r_atomic_goal "at" true)
                            )
                            (c_bot)
                        )
                    )
                )
            )
        )
        (:numerical
            (:symbol t)
            (:expression
                (n_distance
                    (c_some
                        (r_inverse
                            (r_atomic_state "at")
                        )
                        (c_atomic_state "truck")
                    )
                    (r_atomic_state "adjacent")
                    (c_some
                        (r_inverse
                            (r_atomic_goal "at" true)
                        )
                        (c_top)
                    )
                )
            )
        )
    )
    (:rules
        (:rule
            (:symbol auto12)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (greater_zero u)
                        (positive not_H)
                        (greater_zero p)
                    )
                    (:effects
                        (unchanged not_H)
                        (decreases p)
                    )
                )
            )
        )
        (:rule
            (:symbol auto13)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (greater_zero u)
                        (positive not_H)
                        (equal_zero p)
                    )
                    (:effects
                        (negative not_H)
                    )
                )
            )
        )
        (:rule
            (:symbol auto14)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (greater_zero u)
                        (negative not_H)
                        (greater_zero t)
                    )
                    (:effects
                        (unchanged not_H)
                        (unchanged u)
                        (decreases t)
                    )
                )
            )
        )
        (:rule
            (:symbol auto15)
            (:expression
                (:source-memory m0)
                (:target-memory m0)
                (:policy
                    (:conditions
                        (greater_zero u)
                        (negative not_H)
                        (equal_zero t)
                    )
                    (:effects
                        (decreases u)
                        (positive not_H)
                        (unchanged p)
                    )
                )
            )
        )
    )
))RUNIR";
}

}  // namespace runir::kr::policy
