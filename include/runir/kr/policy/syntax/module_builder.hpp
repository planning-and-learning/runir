// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_MODULE_BUILDER_HPP_
#define RUNIR_KR_POLICY_SYNTAX_MODULE_BUILDER_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/policy/syntax/module_data.hpp"
#include "runir/kr/policy/syntax/module_view.hpp"
#include "runir/kr/policy/syntax/reset_pair_builder.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace urd
{

/// The builder of Module: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::Module, C>
{
    urd::key<runir::kr::policy::Module> index;
    urd::child<runir::kr::policy::ModuleSymbol, C> symbol;
    urd::Store<urd::sequence<urd::child<runir::kr::indexicals::Argument<runir::kr::description_logic::ConceptTag>, C>>> concept_arguments;
    urd::Store<urd::sequence<urd::child<runir::kr::indexicals::Argument<runir::kr::description_logic::RoleTag>, C>>> role_arguments;
    urd::Store<urd::sequence<urd::child<runir::kr::indexicals::Argument<runir::kr::description_logic::BooleanTag>, C>>> boolean_arguments;
    urd::Store<urd::sequence<urd::child<runir::kr::indexicals::Argument<runir::kr::description_logic::NumericalTag>, C>>> numerical_arguments;
    urd::Store<urd::sequence<urd::child<runir::kr::indexicals::Register<runir::kr::description_logic::ConceptTag>, C>>> concept_registers;
    urd::Store<urd::sequence<urd::child<runir::kr::indexicals::Register<runir::kr::description_logic::RoleTag>, C>>> role_registers;
    urd::Store<urd::sequence<urd::child<runir::kr::features::Feature<runir::kr::features::RelationTag>, C>>> relation_features;
    urd::Store<urd::sequence<urd::child<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>, C>>> boolean_features;
    urd::Store<urd::sequence<urd::child<runir::kr::features::Feature<runir::kr::description_logic::NumericalTag>, C>>> numerical_features;
    urd::child<runir::kr::policy::MemoryState, C> entry_memory_state;
    urd::Store<urd::sequence<urd::child<runir::kr::policy::MemoryState, C>>> memory_states;
    urd::Store<urd::sequence<urd::Store<urd::sequence<urd::child<runir::kr::policy::RuleVariant, C>>>>> memory_transitions;
    urd::flat_string datalog;
    bool indexical = false;
    urd::Store<urd::sequence<urd::builder<runir::kr::policy::ResetPair, C>>> reset_pairs;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"symbol", &builder::symbol>,
                           urd::field<"concept_arguments", &builder::concept_arguments>,
                           urd::field<"role_arguments", &builder::role_arguments>,
                           urd::field<"boolean_arguments", &builder::boolean_arguments>,
                           urd::field<"numerical_arguments", &builder::numerical_arguments>,
                           urd::field<"concept_registers", &builder::concept_registers>,
                           urd::field<"role_registers", &builder::role_registers>,
                           urd::field<"relation_features", &builder::relation_features>,
                           urd::field<"boolean_features", &builder::boolean_features>,
                           urd::field<"numerical_features", &builder::numerical_features>,
                           urd::field<"entry_memory_state", &builder::entry_memory_state>,
                           urd::field<"memory_states", &builder::memory_states>,
                           urd::field<"memory_transitions", &builder::memory_transitions>,
                           urd::field<"datalog", &builder::datalog>,
                           urd::field<"indexical", &builder::indexical>,
                           urd::field<"reset_pairs", &builder::reset_pairs>> {};
    }
};

}  // namespace urd

#endif
