// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_MODULE_DATA_HPP_
#define RUNIR_KR_POLICY_SYNTAX_MODULE_DATA_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/syntax/reset_pair_data.hpp"
#include "runir/kr/policy/syntax/rule_data.hpp"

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
struct data<runir::kr::policy::Module>
{
    urd::key<runir::kr::policy::Module> index;
    urd::index<runir::kr::policy::ModuleSymbol> symbol;
    urd::Store<urd::sequence<urd::index<runir::kr::dl::Argument<runir::kr::dl::ConceptTag>>>, urd::flat> concept_arguments;
    urd::Store<urd::sequence<urd::index<runir::kr::dl::Argument<runir::kr::dl::RoleTag>>>, urd::flat> role_arguments;
    urd::Store<urd::sequence<urd::index<runir::kr::dl::Argument<runir::kr::dl::BooleanTag>>>, urd::flat> boolean_arguments;
    urd::Store<urd::sequence<urd::index<runir::kr::dl::Argument<runir::kr::dl::NumericalTag>>>, urd::flat> numerical_arguments;
    urd::Store<urd::sequence<urd::index<runir::kr::dl::Register<runir::kr::dl::ConceptTag>>>, urd::flat> concept_registers;
    urd::Store<urd::sequence<urd::index<runir::kr::dl::Register<runir::kr::dl::RoleTag>>>, urd::flat> role_registers;
    urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::dl::ConceptTag>>>, urd::flat> concept_features;
    urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::dl::RoleTag>>>, urd::flat> role_features;
    urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::dl::BooleanTag>>>, urd::flat> boolean_features;
    urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::dl::NumericalTag>>>, urd::flat> numerical_features;
    urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::features::QueryFeature>>>, urd::flat> query_features;
    urd::index<runir::kr::policy::MemoryState> entry_memory_state;
    urd::Store<urd::sequence<urd::index<runir::kr::policy::MemoryState>>, urd::flat> memory_states;
    urd::Store<urd::sequence<urd::Store<urd::sequence<urd::index<runir::kr::policy::RuleVariant>>, urd::flat>>, urd::flat> memory_transitions;
    /// The rules of its :datalog section as written (empty without one): printed back, so that the module parses again.
    urd::flat_string datalog;
    /// Whether it has a :reset-spo section: then its concept features have histories (docs/concept-policies.rst).
    bool indexical = false;
    /// Its :reset-spo section's pairs (none without one).
    urd::Store<urd::sequence<urd::data<runir::kr::policy::ResetPair>>, urd::flat> reset_pairs;
    data() = default;

    // Arguments and registers live in the description-logic repository, hence the separate context parameter.
    data(urd::index<runir::kr::policy::ModuleSymbol> symbol_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::Argument<runir::kr::dl::ConceptTag>>>, urd::flat> concept_arguments_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::Argument<runir::kr::dl::RoleTag>>>, urd::flat> role_arguments_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::Argument<runir::kr::dl::BooleanTag>>>, urd::flat> boolean_arguments_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::Argument<runir::kr::dl::NumericalTag>>>, urd::flat> numerical_arguments_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::Register<runir::kr::dl::ConceptTag>>>, urd::flat> concept_registers_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::Register<runir::kr::dl::RoleTag>>>, urd::flat> role_registers_,
         urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::dl::ConceptTag>>>, urd::flat> concept_features_,
         urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::dl::RoleTag>>>, urd::flat> role_features_,
         urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::dl::BooleanTag>>>, urd::flat> boolean_features_,
         urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::dl::NumericalTag>>>, urd::flat> numerical_features_,
         urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::features::QueryFeature>>>, urd::flat> query_features_,
         urd::index<runir::kr::policy::MemoryState> entry_memory_state_,
         urd::Store<urd::sequence<urd::index<runir::kr::policy::MemoryState>>, urd::flat> memory_states_,
         urd::Store<urd::sequence<urd::Store<urd::sequence<urd::index<runir::kr::policy::RuleVariant>>, urd::flat>>, urd::flat>
             memory_transitions_,
         urd::flat_string datalog_,
         bool indexical_,
         urd::Store<urd::sequence<urd::data<runir::kr::policy::ResetPair>>, urd::flat> reset_pairs_) :
        index(),
        symbol(symbol_),
        concept_arguments(std::move(concept_arguments_)),
        role_arguments(std::move(role_arguments_)),
        boolean_arguments(std::move(boolean_arguments_)),
        numerical_arguments(std::move(numerical_arguments_)),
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
        datalog(std::move(datalog_)),
        indexical(indexical_),
        reset_pairs(std::move(reset_pairs_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"symbol", &data::symbol>,
                           urd::field<"concept_arguments", &data::concept_arguments>,
                           urd::field<"role_arguments", &data::role_arguments>,
                           urd::field<"boolean_arguments", &data::boolean_arguments>,
                           urd::field<"numerical_arguments", &data::numerical_arguments>,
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
                           urd::field<"datalog", &data::datalog>,
                           urd::field<"indexical", &data::indexical>,
                           urd::field<"reset_pairs", &data::reset_pairs>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::Module> key() const noexcept { return urd::key<runir::kr::policy::Module>(index); }
};

}  // namespace urd

#endif
