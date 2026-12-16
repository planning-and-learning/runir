// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_EXECUTION_DATA_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_EXECUTION_DATA_HPP_

#include "runir/kr/description_logic/semantics/call_arguments_data.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/register_values_data.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/semantics/execution_declarations.hpp"

#include <cista/containers/optional.h>
#include <optional>
#include <tuple>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <tyr/planning/declarations.hpp>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

/// An activation: its module, memory state, registers and arguments.
template<>
struct data<runir::kr::policy::Histories>
{
    urd::key<runir::kr::policy::Histories> index;
    urd::Store<urd::sequence<urd::index<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::ConceptTag>>>, urd::flat> concepts;

    data() = default;

    data(urd::Store<urd::sequence<urd::index<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::ConceptTag>>>, urd::flat> concepts_) :
        index(),
        concepts(std::move(concepts_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"concepts", &data::concepts>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::Histories> key() const noexcept { return urd::key<runir::kr::policy::Histories>(index); }
};

template<>
struct data<runir::kr::policy::ModuleState>
{
    urd::key<runir::kr::policy::ModuleState> index;
    urd::index<runir::kr::policy::Module> mod;
    urd::index<runir::kr::policy::MemoryState> memory_state;
    urd::index<runir::kr::description_logic::semantics::RegisterValues> registers;
    urd::index<runir::kr::description_logic::semantics::CallArguments> arguments;
    urd::index<runir::kr::policy::Histories> histories;

    data() = default;

    data(urd::index<runir::kr::policy::Module> mod_,
         urd::index<runir::kr::policy::MemoryState> memory_state_,
         urd::index<runir::kr::description_logic::semantics::RegisterValues> registers_,
         urd::index<runir::kr::description_logic::semantics::CallArguments> arguments_,
         urd::index<runir::kr::policy::Histories> histories_) :
        index(),
        mod(mod_),
        memory_state(memory_state_),
        registers(registers_),
        arguments(arguments_),
        histories(histories_)
    {
    }

    static constexpr bool copyable() noexcept
    {
        static_assert(std::is_trivially_copyable_v<data>, "a copyable record is trivially copyable");
        return true;
    }

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"mod", &data::mod>,
                           urd::field<"memory_state", &data::memory_state>,
                           urd::field<"registers", &data::registers>,
                           urd::field<"arguments", &data::arguments>,
                           urd::field<"histories", &data::histories>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::ModuleState> key() const noexcept { return urd::key<runir::kr::policy::ModuleState>(index); }
};

/// A frame: the suspended activation (its memory state the one to return to), the call rule that suspended it, the
/// values of the call rule's effect features at the call (checked at the return) and its caller.
template<>
struct data<runir::kr::policy::CallStack>
{
    urd::key<runir::kr::policy::CallStack> index;
    urd::index<runir::kr::policy::ModuleState> module_state;
    urd::index<runir::kr::policy::Rule<runir::kr::policy::CallTag>> rule;
    urd::index<runir::kr::description_logic::semantics::CallArguments> values;
    urd::flat_optional<urd::index<runir::kr::policy::CallStack>> caller;

    data() = default;

    data(urd::index<runir::kr::policy::ModuleState> module_state_,
         urd::index<runir::kr::policy::Rule<runir::kr::policy::CallTag>> rule_,
         urd::index<runir::kr::description_logic::semantics::CallArguments> values_,
         urd::flat_optional<urd::index<runir::kr::policy::CallStack>> caller_) :
        index(),
        module_state(module_state_),
        rule(rule_),
        values(values_),
        caller(std::move(caller_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"module_state", &data::module_state>,
                           urd::field<"rule", &data::rule>,
                           urd::field<"values", &data::values>,
                           urd::field<"caller", &data::caller>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::CallStack> key() const noexcept { return urd::key<runir::kr::policy::CallStack>(index); }
};

/// A program state: its planning state, activation and call stack (its program is its creator's: an expander's, an
/// evaluation environment's).
template<tyr::TaskKind Kind>
struct data<runir::kr::policy::ProgramState<Kind>>
{
    urd::key<runir::kr::policy::ProgramState<Kind>> index;
    urd::index<tyr::planning::State<Kind>> state;
    urd::index<runir::kr::policy::ModuleState> module_state;
    urd::flat_optional<urd::index<runir::kr::policy::CallStack>> call_stack;

    data() = default;

    data(urd::index<tyr::planning::State<Kind>> state_,
         urd::index<runir::kr::policy::ModuleState> module_state_,
         urd::flat_optional<urd::index<runir::kr::policy::CallStack>> call_stack_) :
        index(),
        state(state_),
        module_state(module_state_),
        call_stack(std::move(call_stack_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"state", &data::state>, urd::field<"module_state", &data::module_state>, urd::field<"call_stack", &data::call_stack>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::ProgramState<Kind>> key() const noexcept { return urd::key<runir::kr::policy::ProgramState<Kind>>(index); }
};

}  // namespace urd

#endif
