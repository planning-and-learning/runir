// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/declarations.hpp"

#include <concepts>
#include <runir/kr/policy/syntax/module_data.hpp>
#include <runir/kr/policy/syntax/module_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::policy_module
{

using Entity = kr::policy::Module;
using Index = urd::index<Entity>;
using Data = urd::data<Entity>;
using View = urd::index_view<Entity, kr::policy::Repository>;

static_assert(std::constructible_from<Index, ygg::uint_t>);
static_assert(std::totally_ordered<Index>);
static_assert(std::totally_ordered<Data>);
static_assert(std::totally_ordered<View>);
static_assert(std::same_as<View, kr::policy::ModuleView>);
static_assert(std::same_as<kr::policy::ConceptRegisterView, urd::index_view<kr::indexicals::Register<kr::description_logic::ConceptTag>, kr::indexicals::Repository>>);
static_assert(std::same_as<kr::policy::RoleRegisterView, urd::index_view<kr::indexicals::Register<kr::description_logic::RoleTag>, kr::indexicals::Repository>>);
static_assert(requires(Data& data) {
    data.index;
    data.symbol;
    data.concept_arguments;
    data.role_arguments;
    data.boolean_arguments;
    data.numerical_arguments;
    data.concept_registers;
    data.role_registers;
    data.relation_features;
    data.boolean_features;
    data.numerical_features;
    data.entry_memory_state;
    data.memory_states;
    data.memory_transitions;
});
static_assert(requires(const View& view) {
    view.index();
    view.symbol();
    view.template arguments<kr::description_logic::ConceptTag>();
    view.template arguments<kr::description_logic::RoleTag>();
    view.template arguments<kr::description_logic::BooleanTag>();
    view.template arguments<kr::description_logic::NumericalTag>();
    view.template registers<kr::description_logic::ConceptTag>();
    view.template registers<kr::description_logic::RoleTag>();
    view.template features<kr::features::RelationTag>();
    view.template features<kr::description_logic::BooleanTag>();
    view.template features<kr::description_logic::NumericalTag>();
    view.relation_features();
    view.entry_memory_state();
    view.memory_states();
    view.memory_transitions();
});

}
