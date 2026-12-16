// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"
#include "pyrunir/kr/description_logic/serialization.hpp"

#include <runir/kr/relational/expression/syntax/query_view.hpp>
#include <runir/kr/description_logic/syntax/record_view.hpp>
#include <runir/kr/policy/semantics/execution_view.hpp>
#include <runir/kr/policy/syntax/formatter.hpp>
#include <tyr/formalism/planning/formatter.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>
#include <tyr/formalism/planning/planning_task.hpp>
#include <tyr/formalism/repository.hpp>
#include <tyr/planning/environments/deterministic/plans/plan_view.hpp>
#include <tyr/planning/environments/deterministic/successors/successor_view.hpp>
#include <tyr/planning/nodes/node_view.hpp>
#include <tyr/planning/states/state_view.hpp>
#include <tyr/planning/tasks/ground/task.hpp>
#include <tyr/planning/tasks/lifted/task.hpp>

namespace runir::kr::policy
{
void bind_execution_serialization()
{
    using ControlViews = boost::mp11::mp_list<runir::kr::policy::ModuleStateView, runir::kr::policy::CallStackView, runir::kr::policy::HistoriesView>;
    using GroundViews = boost::mp11::mp_list<runir::kr::policy::ProgramStateView<tyr::GroundTag>>;
    using LiftedViews = boost::mp11::mp_list<runir::kr::policy::ProgramStateView<tyr::LiftedTag>>;
    ygg::python::bind_serialization(boost::mp11::mp_append<ControlViews, GroundViews, LiftedViews> {});
}
}  // namespace runir::kr::policy
