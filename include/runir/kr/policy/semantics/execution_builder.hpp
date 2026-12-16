// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_EXECUTION_BUILDER_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_EXECUTION_BUILDER_HPP_

#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/policy/semantics/control_repository.hpp"
#include "runir/kr/policy/semantics/control_view.hpp"
#include "runir/kr/policy/semantics/execution_data.hpp"
#include "runir/kr/policy/syntax/module_view.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/policy/syntax/memory_state_view.hpp"

#include <optional>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/states/state_view.hpp>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of ModuleState: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::ModuleState, C>
{
    urd::key<runir::kr::policy::ModuleState> index;
    urd::child<runir::kr::policy::Module, ::runir::kr::policy::Repository> mod;
    urd::child<runir::kr::policy::MemoryState, ::runir::kr::policy::Repository> memory_state;
    urd::child<runir::kr::description_logic::semantics::RegisterValues, ::runir::kr::description_logic::semantics::DenotationRepository> registers;
    urd::child<runir::kr::description_logic::semantics::CallArguments, ::runir::kr::description_logic::semantics::DenotationRepository> arguments;
    urd::child<runir::kr::policy::Histories, C> histories;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"mod", &builder::mod>,
                           urd::field<"memory_state", &builder::memory_state>,
                           urd::field<"registers", &builder::registers>,
                           urd::field<"arguments", &builder::arguments>,
                           urd::field<"histories", &builder::histories>> {};
    }
};

/// The builder of Histories: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::Histories, C>
{
    urd::key<runir::kr::policy::Histories> index;
    urd::Store<urd::sequence<urd::child<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::ConceptTag>, ::runir::kr::description_logic::semantics::DenotationRepository>>>
        concepts;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"concepts", &builder::concepts>> {}; }
};

/// The builder of CallStack: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::CallStack, C>
{
    urd::key<runir::kr::policy::CallStack> index;
    urd::child<runir::kr::policy::ModuleState, C> module_state;
    urd::child<runir::kr::policy::Rule<runir::kr::policy::CallTag>, ::runir::kr::policy::Repository> rule;
    urd::child<runir::kr::description_logic::semantics::CallArguments, ::runir::kr::description_logic::semantics::DenotationRepository> values;
    std::optional<urd::child<runir::kr::policy::CallStack, C>> caller;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"module_state", &builder::module_state>,
                           urd::field<"rule", &builder::rule>,
                           urd::field<"values", &builder::values>,
                           urd::field<"caller", &builder::caller>> {};
    }
};

/// The builder of ProgramState: its record's members, each the counterpart of its record's.
template<tyr::TaskKind Kind, typename C>
struct builder<runir::kr::policy::ProgramState<Kind>, C>
{
    urd::key<runir::kr::policy::ProgramState<Kind>> index;
    urd::child<tyr::planning::State<Kind>, ::tyr::planning::StateRepository<Kind>> state;
    urd::child<runir::kr::policy::ModuleState, ::runir::kr::policy::ControlRepository> module_state;
    std::optional<urd::child<runir::kr::policy::CallStack, ::runir::kr::policy::ControlRepository>> call_stack;

    static constexpr auto fields() noexcept
    {
        return urd::
            Fields<urd::field<"state", &builder::state>, urd::field<"module_state", &builder::module_state>, urd::field<"call_stack", &builder::call_stack>> {};
    }
};

}  // namespace urd

#endif
