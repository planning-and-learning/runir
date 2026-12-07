// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_ICP_MODULE_DATA_HPP_
#define RUNIR_KR_PS_ICP_MODULE_DATA_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/ps/dl/declarations.hpp"
#include "runir/kr/ps/icp/declarations.hpp"
#include "runir/kr/ps/icp/object_reference.hpp"
#include "runir/kr/ps/icp/reset_pair_data.hpp"
#include "runir/kr/ps/icp/rule_data.hpp"

#include <cista/containers/vector.h>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>

namespace urd
{

template<>
struct data<runir::kr::ps::icp::Module>
{
    urd::key<runir::kr::ps::icp::Module> index;
    urd::index<runir::kr::ps::ModuleSymbol<runir::kr::IcpFamilyTag>> symbol;
    urd::Store<urd::sequence<urd::index<runir::kr::dl::Register<runir::kr::dl::ConceptTag>>>, urd::flat> concept_registers;
    urd::Store<urd::sequence<urd::index<runir::kr::dl::Register<runir::kr::dl::RoleTag>>>, urd::flat> role_registers;
    urd::Store<urd::sequence<urd::index<runir::kr::ps::Feature<runir::kr::IcpFamilyTag, runir::kr::dl::ConceptTag>>>, urd::flat> concept_features;
    urd::Store<urd::sequence<urd::index<runir::kr::ps::Feature<runir::kr::IcpFamilyTag, runir::kr::dl::RoleTag>>>, urd::flat> role_features;
    urd::Store<urd::sequence<urd::index<runir::kr::ps::Feature<runir::kr::IcpFamilyTag, runir::kr::dl::BooleanTag>>>, urd::flat> boolean_features;
    urd::Store<urd::sequence<urd::index<runir::kr::ps::Feature<runir::kr::IcpFamilyTag, runir::kr::dl::NumericalTag>>>, urd::flat> numerical_features;
    urd::Store<urd::sequence<urd::index<runir::kr::ps::Feature<runir::kr::IcpFamilyTag, runir::kr::ps::dl::QueryFeature>>>, urd::flat> query_features;
    urd::index<runir::kr::ps::MemoryState<runir::kr::IcpFamilyTag>> entry_memory_state;
    urd::Store<urd::sequence<urd::index<runir::kr::ps::MemoryState<runir::kr::IcpFamilyTag>>>, urd::flat> memory_states;
    urd::Store<urd::sequence<urd::Store<urd::sequence<urd::index<runir::kr::ps::Rule<runir::kr::IcpFamilyTag>>>, urd::flat>>, urd::flat> memory_transitions;
    urd::Store<urd::sequence<urd::data<runir::kr::ps::icp::ResetPair>>, urd::flat> reset_pairs;

    data() = default;

    // Registers live in the description-logic repository, hence the separate context parameter.
    data(urd::index<runir::kr::ps::ModuleSymbol<runir::kr::IcpFamilyTag>> symbol_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::Register<runir::kr::dl::ConceptTag>>>, urd::flat> concept_registers_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::Register<runir::kr::dl::RoleTag>>>, urd::flat> role_registers_,
         urd::Store<urd::sequence<urd::index<runir::kr::ps::Feature<runir::kr::IcpFamilyTag, runir::kr::dl::ConceptTag>>>, urd::flat> concept_features_,
         urd::Store<urd::sequence<urd::index<runir::kr::ps::Feature<runir::kr::IcpFamilyTag, runir::kr::dl::RoleTag>>>, urd::flat> role_features_,
         urd::Store<urd::sequence<urd::index<runir::kr::ps::Feature<runir::kr::IcpFamilyTag, runir::kr::dl::BooleanTag>>>, urd::flat> boolean_features_,
         urd::Store<urd::sequence<urd::index<runir::kr::ps::Feature<runir::kr::IcpFamilyTag, runir::kr::dl::NumericalTag>>>, urd::flat> numerical_features_,
         urd::Store<urd::sequence<urd::index<runir::kr::ps::Feature<runir::kr::IcpFamilyTag, runir::kr::ps::dl::QueryFeature>>>, urd::flat> query_features_,
         urd::index<runir::kr::ps::MemoryState<runir::kr::IcpFamilyTag>> entry_memory_state_,
         urd::Store<urd::sequence<urd::index<runir::kr::ps::MemoryState<runir::kr::IcpFamilyTag>>>, urd::flat> memory_states_,
         urd::Store<urd::sequence<urd::Store<urd::sequence<urd::index<runir::kr::ps::Rule<runir::kr::IcpFamilyTag>>>, urd::flat>>, urd::flat>
             memory_transitions_,
         urd::Store<urd::sequence<urd::data<runir::kr::ps::icp::ResetPair>>, urd::flat> reset_pairs_) :
        index(),
        symbol(symbol_),
        concept_registers(std::move(concept_registers_)),
        role_registers(std::move(role_registers_)),
        concept_features(std::move(concept_features_)),
        role_features(std::move(role_features_)),
        boolean_features(std::move(boolean_features_)),
        numerical_features(std::move(numerical_features_)),
        query_features(std::move(query_features_)),
        entry_memory_state(entry_memory_state_),
        memory_states(std::move(memory_states_)),
        memory_transitions(std::move(memory_transitions_)),
        reset_pairs(std::move(reset_pairs_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"symbol", &data::symbol>,
                           urd::field<"concept_registers", &data::concept_registers>,
                           urd::field<"role_registers", &data::role_registers>,
                           urd::field<"concept_features", &data::concept_features>,
                           urd::field<"role_features", &data::role_features>,
                           urd::field<"boolean_features", &data::boolean_features>,
                           urd::field<"numerical_features", &data::numerical_features>,
                           urd::field<"query_features", &data::query_features>,
                           urd::field<"entry_memory_state", &data::entry_memory_state>,
                           urd::field<"memory_states", &data::memory_states>,
                           urd::field<"memory_transitions", &data::memory_transitions>,
                           urd::field<"reset_pairs", &data::reset_pairs>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::ps::icp::Module> key() const noexcept { return urd::key<runir::kr::ps::icp::Module>(index); }
};

}  // namespace urd

#endif
