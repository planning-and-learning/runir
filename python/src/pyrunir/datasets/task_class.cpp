// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"
#include "pyrunir/module.hpp"

#include <memory>
#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/vector.h>
#include <runir/datasets/task_class.hpp>
#include <tyr/planning/axioms/axiom_evaluator.hpp>
#include <tyr/planning/states/state_builder.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/successors/ground/successor_generator.hpp>
#include <tyr/planning/successors/lifted/successor_generator.hpp>
#include <tyr/planning/tasks/ground/task.hpp>
#include <tyr/planning/tasks/lifted/task.hpp>
#include <utility>
#include <yggdrasil/execution/onetbb.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::datasets
{

namespace
{

template<tyr::TaskKind Kind>
void bind_task_class_for_kind(nb::module_& m, const char* prefix)
{
    using namespace nb::literals;
    using TaskClassT = TaskClass<Kind>;
    using TaskSearchContextT = TaskSearchContext<Kind>;
    using TaskClassSearchContextsT = TaskClassSearchContexts<Kind>;

    auto task_class = nb::class_<TaskClassT>(m, (std::string(prefix) + "TaskClass").c_str())  //
                          .def(nb::init<>())
                          .def_rw("tasks", &TaskClassT::tasks);
    urd::python::add_comparison(task_class);

    nb::class_<TaskSearchContextT>(m, (std::string(prefix) + "TaskSearchContext").c_str())  //
        .def(nb::new_([]() { return TaskSearchContextT::create(); }))
        .def(nb::new_([](tyr::planning::TaskPtr<Kind> task, ygg::ExecutionContextPtr execution_context)
                      { return TaskSearchContextT::create(std::move(task), std::move(execution_context)); }),
             "task"_a,
             "execution_context"_a)
        .def_rw("task", &TaskSearchContextT::task)
        .def_rw("execution_context", &TaskSearchContextT::execution_context)
        .def_rw("axiom_evaluator", &TaskSearchContextT::axiom_evaluator)
        .def_rw("state_repository", &TaskSearchContextT::state_repository)
        .def_rw("successor_generator", &TaskSearchContextT::successor_generator);

    nb::class_<TaskClassSearchContextsT>(m, (std::string(prefix) + "TaskClassSearchContexts").c_str())  //
        .def(nb::init<>())
        .def(nb::init<const TaskClassT&, ygg::ExecutionContextPtr>(), "task_class"_a, "execution_context"_a)
        .def_rw("contexts", &TaskClassSearchContextsT::contexts);
}

}  // namespace

void bind_task_class(nb::module_& m)
{
    bind_task_class_for_kind<tyr::GroundTag>(m, "Ground");
    bind_task_class_for_kind<tyr::LiftedTag>(m, "Lifted");
}

}  // namespace runir::datasets
