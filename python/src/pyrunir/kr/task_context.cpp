// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"
#include "pyrunir/module.hpp"

#include <nanobind/stl/shared_ptr.h>
#include <runir/kr/description_logic/semantics/denotation_repository.hpp>
#include <runir/kr/domain_context.hpp>
#include <runir/kr/policy/semantics/execution_repository.hpp>
#include <runir/kr/policy/semantics/execution_data.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/task_context.hpp>

namespace runir::kr
{

namespace
{

template<tyr::TaskKind Kind>
void bind_task_context_for_kind(nb::module_& m, const char* prefix)
{
    using namespace nb::literals;
    using TaskContextT = TaskContext<Kind>;

    nb::class_<TaskContextT>(m, (std::string(prefix) + "TaskContext").c_str())
        .def(nb::new_(&TaskContextT::create), "domain_context"_a, "search_context"_a)
        .def_ro("domain_context", &TaskContextT::domain_context)
        .def_ro("search_context", &TaskContextT::search_context)
        .def_ro("description_logic_builder", &TaskContextT::description_logic_builder)
        .def_ro("description_logic_denotation_repository", &TaskContextT::description_logic_denotation_repository)
        .def_ro("execution_repository", &TaskContextT::execution_repository)
        .def_ro("execution_builder", &TaskContextT::execution_builder);
}

}  // namespace

void bind_task_context(nb::module_& m)
{
    bind_task_context_for_kind<tyr::GroundTag>(m, "Ground");
    bind_task_context_for_kind<tyr::LiftedTag>(m, "Lifted");
}

}  // namespace runir::kr
