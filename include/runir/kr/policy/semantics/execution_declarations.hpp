// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_EXECUTION_DECLARATIONS_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_EXECUTION_DECLARATIONS_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"

#include <boost/mp11.hpp>
#include <memory>
#include <tyr/planning/declarations.hpp>
#include <urd/elements/concepts.hpp>
#include <urd/elements/flat_containers_decl.hpp>
#include <urd/elements/out_of_line.hpp>
#include <urd/store_decl.hpp>

namespace runir::kr::policy
{

/// An activation of a module: its module, memory state, registers and arguments (no planning state), shared by the
/// program states that run in it.
struct ModuleState
{
    using storage = urd::interned;
    static constexpr auto name = "ModuleState";
};

/// A frame of the call stack: the suspended activation (its memory state the one to return to) and its own caller.
struct CallStack
{
    using storage = urd::interned;
    static constexpr auto name = "CallStack";
};

/// A program's state: its planning state, activation and call stack.
template<tyr::TaskKind Kind>
struct ProgramState
{
    static constexpr std::string_view name = urd::joined_name<"ProgramState", Kind::name>;
    using storage = urd::interned;
};

/// The records of a program's control, whatever the task's kind: activations and frames.
/// An activation's concept histories (docs/concept-policies.rst): one denotation per concept feature of an indexical
/// module, none for any other module.
struct Histories
{
    using storage = urd::interned;
    static constexpr auto name = "Histories";
};

using ControlRepositoryTypes = boost::mp11::mp_list<ModuleState, CallStack, Histories>;

template<tyr::TaskKind Kind>
using ExecutionRepositoryTypes = boost::mp11::mp_list<ProgramState<Kind>>;


using ModuleStateView = urd::index_view<ModuleState, ControlRepository>;

using CallStackView = urd::index_view<CallStack, ControlRepository>;
using HistoriesView = urd::index_view<Histories, ControlRepository>;

template<tyr::TaskKind Kind>
using ProgramStateView = urd::index_view<ProgramState<Kind>, policy::ExecutionRepository<Kind>>;

using ModuleStateBuilderView = urd::borrowed_view<ModuleState, ControlRepository, urd::builder<ModuleState, ControlRepository>>;

template<tyr::TaskKind Kind>
using ProgramStateBuilderView = urd::borrowed_view<ProgramState<Kind>,
                                                   policy::ExecutionRepository<Kind>,
                                                   urd::builder<ProgramState<Kind>, policy::ExecutionRepository<Kind>>>;

/// A program state as the execution storage holds it: a builder of its own, shared. urd's insert interns it.
template<tyr::TaskKind Kind>
using StoredProgramState = std::shared_ptr<urd::builder<ProgramState<Kind>, policy::ExecutionRepository<Kind>>>;

}  // namespace runir::kr::policy

/// The control and execution repositories' builders, of their kinds, are written (as are their views), compared and
/// hashed out of line, in src/kr/policy/syntax/formatter_0.cpp: a source writing or comparing a record calls them instead of
/// compiling them for every record below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::policy::ControlRepository>
{
    using kinds = runir::kr::policy::ControlRepositoryTypes;
};

template<tyr::TaskKind Kind>
struct urd::out_of_line<runir::kr::policy::ExecutionRepository<Kind>>
{
    using kinds = runir::kr::policy::ExecutionRepositoryTypes<Kind>;
};

#endif
