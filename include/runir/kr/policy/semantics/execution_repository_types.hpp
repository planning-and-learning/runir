// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_EXECUTION_REPOSITORY_TYPES_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_EXECUTION_REPOSITORY_TYPES_HPP_

#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/features/semantics/value_builder.hpp"
#include "runir/kr/policy/semantics/execution_builder.hpp"
#include "runir/kr/policy/semantics/execution_data.hpp"

#include <boost/mp11.hpp>
#include <tyr/declarations.hpp>
#include <tyr/planning/declarations.hpp>
#include <yggdrasil/formalism/builder.hpp>

namespace runir::kr::policy
{

/// The builders and scratch records of the control records, and the scratch records of the value repository's rows
/// (each naming an interned schema), which interning a control record's builder interns there (its registers, its arguments).
struct ControlBuilders :
    boost::mp11::mp_apply<ygg::formalism::Builders, boost::mp11::mp_append<ControlRepositoryTypes, boost::mp11::mp_list<runir::kr::features::ValueRow>>>
{
};

using ControlBuilder = ygg::formalism::BasicBuilderStorage<ControlRepository, ControlBuilders>;

/// The builders and scratch records of the execution records, and the scratch records of the control records, of the
/// value repository's rows (each naming an interned schema) and of the planning states, which interning an execution record's builder
/// interns there (its activation, its frames; its planning state and its storages, in the state repository).
template<tyr::TaskKind Kind>
struct ExecutionBuilders :
    boost::mp11::mp_apply<ygg::formalism::Builders,
                          boost::mp11::mp_append<ExecutionRepositoryTypes<Kind>,
                                                 ControlRepositoryTypes,
                                                 boost::mp11::mp_list<runir::kr::features::ValueRow>,
                                                 boost::mp11::mp_list<tyr::planning::State<Kind>,
                                                                      tyr::planning::FactStorage<Kind>,
                                                                      tyr::planning::AtomStorage<Kind>,
                                                                      tyr::planning::NumericStorage<Kind>,
                                                                      tyr::planning::Timeline>>>
{
};

template<tyr::TaskKind Kind>
using ExecutionBuilder = ygg::formalism::BasicBuilderStorage<runir::kr::policy::ExecutionRepository<Kind>, ExecutionBuilders<Kind>>;

/// The execution repositories of the policy language, by task kind.
using GroundExecutionRepository = runir::kr::policy::ExecutionRepository<tyr::GroundTag>;
using LiftedExecutionRepository = runir::kr::policy::ExecutionRepository<tyr::LiftedTag>;
using GroundExecutionBuilder = ExecutionBuilder<tyr::GroundTag>;
using LiftedExecutionBuilder = ExecutionBuilder<tyr::LiftedTag>;

}

#endif
