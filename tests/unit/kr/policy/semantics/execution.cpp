// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/policy/semantics/execution_declarations.hpp"

#include <concepts>
#include <runir/kr/policy/semantics/execution_repository.hpp>
#include <runir/kr/policy/semantics/execution_data.hpp>
#include <runir/kr/policy/semantics/execution_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <tyr/planning/states/state_builder.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::policy_execution
{

namespace
{

/// A view of an index is checked: through the layer that owns it, std::out_of_range where none does.
template<typename Repository, typename Entity>
constexpr bool flat_view_is_nothrow = noexcept(std::declval<const Repository&>().view(std::declval<urd::index<Entity>>()));

template<typename Repository, typename Entity>
constexpr bool indexed_access_is_nothrow = noexcept(std::declval<const Repository&>()[std::declval<urd::index<Entity>>()]);

using Register = kr::indexicals::Register<kr::description_logic::ConceptTag>;
using Denotations = kr::description_logic::semantics::DenotationRepository;
using Registers = kr::description_logic::semantics::RegisterValues;
static_assert(!flat_view_is_nothrow<kr::policy::Repository, Register>);
static_assert(!flat_view_is_nothrow<Denotations, Registers>);
static_assert(!flat_view_is_nothrow<kr::policy::Repository, kr::policy::MemoryState>);
static_assert(!flat_view_is_nothrow<kr::policy::ControlRepository, kr::policy::ModuleState>);
static_assert(!indexed_access_is_nothrow<kr::policy::ControlRepository, kr::policy::ModuleState>);
static_assert(!flat_view_is_nothrow<kr::policy::ControlRepository, kr::policy::Histories>);
static_assert(!indexed_access_is_nothrow<kr::policy::ControlRepository, kr::policy::Histories>);
static_assert(!flat_view_is_nothrow<kr::policy::ExecutionRepository<tyr::GroundTag>, kr::policy::ProgramState<tyr::GroundTag>>);

template<typename Entity, tyr::TaskKind Kind>
using View = urd::index_view<Entity, kr::policy::ExecutionRepository<Kind>>;

template<typename Entity, typename Kind>
concept IndexedDataView = tyr::TaskKind<Kind> && std::constructible_from<urd::index<Entity>, ygg::uint_t> && std::totally_ordered<urd::index<Entity>>
                          && std::totally_ordered<urd::data<Entity>> && std::totally_ordered<View<Entity, Kind>>;

template<typename SharedView>
concept RegisterValuesContract =
    std::same_as<SharedView, kr::description_logic::semantics::RegisterValuesView> && std::totally_ordered<urd::index<kr::description_logic::semantics::RegisterValues>>
    && std::totally_ordered<urd::data<kr::description_logic::semantics::RegisterValues>> && std::totally_ordered<SharedView>
    && requires(urd::data<kr::description_logic::semantics::RegisterValues>& data, const SharedView& view) {
           data.index;
           data.concept_values;
           data.role_values;
           view.index();
           view.template values<kr::description_logic::ConceptTag>();
           view.template values<kr::description_logic::RoleTag>();
       };

template<typename SharedView>
concept CallArgumentsContract =
    std::same_as<SharedView, kr::description_logic::semantics::CallArgumentsView> && std::totally_ordered<urd::index<kr::description_logic::semantics::CallArguments>>
    && std::totally_ordered<urd::data<kr::description_logic::semantics::CallArguments>> && std::totally_ordered<SharedView>
    && requires(urd::data<kr::description_logic::semantics::CallArguments>& data, const SharedView& view) {
           data.index;
           data.concept_arguments;
           data.role_arguments;
           data.boolean_arguments;
           data.numerical_arguments;
           view.index();
           view.template arguments<kr::description_logic::ConceptTag>();
           view.template arguments<kr::description_logic::RoleTag>();
           view.template arguments<kr::description_logic::BooleanTag>();
           view.template arguments<kr::description_logic::NumericalTag>();
       };

/// A control record's view: of the task's control repository, whatever its kind.
template<typename Entity, typename SharedView>
concept IndexedControlView =
    std::same_as<SharedView, urd::index_view<Entity, kr::policy::ControlRepository>> && std::constructible_from<urd::index<Entity>, ygg::uint_t>
    && std::totally_ordered<urd::index<Entity>> && std::totally_ordered<urd::data<Entity>> && std::totally_ordered<SharedView>;

template<typename SharedView>
concept ModuleStateContract =
    IndexedControlView<kr::policy::ModuleState, SharedView> && requires(urd::data<kr::policy::ModuleState>& data, const SharedView& view) {
        data.index;
        data.mod;
        data.memory_state;
        data.registers;
        data.arguments;
        view.index();
        view.mod();
        view.memory_state();
        view.registers();
        view.arguments();
    };

template<typename SharedView>
concept CallStackContract =
    IndexedControlView<kr::policy::CallStack, SharedView> && requires(urd::data<kr::policy::CallStack>& data, const SharedView& view) {
        data.index;
        data.module_state;
        data.rule;
        data.values;
        data.caller;
        view.index();
        view.module_state();
        view.rule();
        view.values();
        view.caller();
    };

template<tyr::TaskKind Kind>
using ProgramState = kr::policy::ProgramState<Kind>;

template<typename Kind>
concept ProgramStateContract =
    tyr::TaskKind<Kind> && IndexedDataView<ProgramState<Kind>, Kind> && std::same_as<View<ProgramState<Kind>, Kind>, kr::policy::ProgramStateView<Kind>>
    && requires(urd::data<ProgramState<Kind>>& data, const View<ProgramState<Kind>, Kind>& view) {
           data.index;
           data.state;
           data.module_state;
           data.call_stack;
           view.index();
           view.state();
           view.module_state();
           view.call_stack();
       };

template<tyr::TaskKind Kind>
consteval bool execution_contracts()
{ return ProgramStateContract<Kind>; }

static_assert(RegisterValuesContract<kr::description_logic::semantics::RegisterValuesView>);
static_assert(CallArgumentsContract<kr::description_logic::semantics::CallArgumentsView>);
static_assert(ModuleStateContract<kr::policy::ModuleStateView>);
static_assert(CallStackContract<kr::policy::CallStackView>);
static_assert(execution_contracts<tyr::GroundTag>());
static_assert(execution_contracts<tyr::LiftedTag>());

}  // namespace

}
