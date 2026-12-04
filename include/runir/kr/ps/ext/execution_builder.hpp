// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_EXT_EXECUTION_BUILDER_HPP_
#define RUNIR_KR_PS_EXT_EXECUTION_BUILDER_HPP_

#include "runir/kr/dl/semantics/declarations.hpp"
#include "runir/kr/dl/semantics/denotation_repository.hpp"
#include "runir/kr/ps/control_repository.hpp"
#include "runir/kr/ps/ext/control_view.hpp"
#include "runir/kr/ps/ext/execution_data.hpp"
#include "runir/kr/ps/ext/module_view.hpp"
#include "runir/kr/ps/ext/repository.hpp"
#include "runir/kr/ps/memory_state_view.hpp"

#include <optional>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/states/state_view.hpp>
#include <urd/elements/pack.hpp>
#include <urd/elements/children.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of ModuleState: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::ps::ext::ModuleState, C>
{
    urd::key<runir::kr::ps::ext::ModuleState> index;
    urd::child<runir::kr::ps::ext::Module, ::runir::kr::ps::ext::Repository> mod;
    urd::child<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>, ::runir::kr::ps::ext::Repository> memory_state;
    urd::child<runir::kr::dl::semantics::RegisterValues, ::runir::kr::dl::semantics::DenotationRepository> registers;
    urd::child<runir::kr::dl::semantics::CallArguments, ::runir::kr::dl::semantics::DenotationRepository> arguments;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"mod", &builder::mod>,
                           urd::field<"memory_state", &builder::memory_state>,
                           urd::field<"registers", &builder::registers>,
                           urd::field<"arguments", &builder::arguments>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of CallStack: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::ps::ext::CallStack, C>
{
    urd::key<runir::kr::ps::ext::CallStack> index;
    urd::child<runir::kr::ps::ext::ModuleState, C> module_state;
    std::optional<urd::child<runir::kr::ps::ext::CallStack, C>> caller;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"module_state", &builder::module_state>, urd::field<"caller", &builder::caller>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of ProgramState: its record's members, each the counterpart of its record's.
template<tyr::TaskKind Kind, typename C>
struct builder<runir::kr::ps::ext::ProgramState<Kind>, C>
{
    urd::key<runir::kr::ps::ext::ProgramState<Kind>> index;
    urd::child<tyr::planning::State<Kind>, ::tyr::planning::StateRepository<Kind>> state;
    urd::child<runir::kr::ps::ext::ModuleState, ::runir::kr::ps::ext::ControlRepository> module_state;
    std::optional<urd::child<runir::kr::ps::ext::CallStack, ::runir::kr::ps::ext::ControlRepository>> call_stack;

    static constexpr auto fields() noexcept
    {
        return urd::
            Fields<urd::field<"state", &builder::state>, urd::field<"module_state", &builder::module_state>, urd::field<"call_stack", &builder::call_stack>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

}  // namespace urd

#endif
