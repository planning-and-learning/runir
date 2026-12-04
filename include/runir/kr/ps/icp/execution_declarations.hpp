// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_ICP_EXECUTION_DECLARATIONS_HPP_
#define RUNIR_KR_PS_ICP_EXECUTION_DECLARATIONS_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/dl/semantics/declarations.hpp"
#include "runir/kr/ps/declarations.hpp"

#include <boost/mp11.hpp>
#include <tyr/planning/declarations.hpp>
#include <urd/elements/concepts.hpp>
#include <urd/elements/flat_containers.hpp>

namespace runir::kr::ps::icp
{

struct Histories
{
    using storage = urd::interned;
    static constexpr auto name = "Histories";
};

template<tyr::TaskKind Kind>
struct ProgramState
{
    static constexpr std::string_view name = urd::joined_name<"ProgramState", Kind::name>;
    using storage = urd::interned;
};

/// The records of a program's control, whatever the task's kind: histories.
using ControlRepositoryTypes = boost::mp11::mp_list<Histories>;

template<tyr::TaskKind Kind>
using ExecutionRepositoryTypes = boost::mp11::mp_list<ProgramState<Kind>>;

using ControlRepository = runir::kr::ps::ControlRepository<IcpFamilyTag>;

template<tyr::TaskKind Kind>
using ProgramStateView = urd::index_view<ProgramState<Kind>, ExecutionRepository<IcpFamilyTag, Kind>>;

using HistoriesView = urd::index_view<Histories, ControlRepository>;

}

#endif
