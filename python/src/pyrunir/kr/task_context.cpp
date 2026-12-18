// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"
#include "pyrunir/module.hpp"

#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/variant.h>
#include <nanobind/stl/vector.h>
#include <runir/kr/domain_context.hpp>
#include <runir/kr/features/semantics/relations.hpp>
#include <runir/kr/features/semantics/value_repository.hpp>
#include <runir/kr/features/semantics/values.hpp>
#include <runir/kr/policy/semantics/execution_data.hpp>
#include <runir/kr/policy/semantics/execution_repository.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/task_context.hpp>
#include <tyr/formalism/object_view.hpp>
#include <vector>

namespace runir::kr
{

namespace
{

/// A relation value's tuples, each a list of the task's objects.
template<tyr::TaskKind Kind>
std::vector<std::vector<tyr::formalism::ObjectView>> tuples(const TaskContext<Kind>& self, const features::Value<features::RelationTag>& value)
{
    const auto& objects = *self.search_context->task->repository();
    auto result = std::vector<std::vector<tyr::formalism::ObjectView>>();
    features::for_each_tuple(value,
                             [&](const auto& tuple)
                             {
                                 auto& named = result.emplace_back();
                                 for (const auto element : tuple)
                                     named.push_back(objects.view(urd::index<tyr::formalism::Object>(static_cast<ygg::uint_t>(element))));
                                 return true;
                             });
    return result;
}

template<tyr::TaskKind Kind>
void bind_task_context_for_kind(nb::module_& m, const char* prefix)
{
    using namespace nb::literals;
    using TaskContextT = TaskContext<Kind>;

    nb::class_<TaskContextT>(m, (std::string(prefix) + "TaskContext").c_str())
        .def(nb::new_(&TaskContextT::create), "domain_context"_a, "search_context"_a)
        .def_ro("domain_context", &TaskContextT::domain_context)
        .def_ro("search_context", &TaskContextT::search_context)
        .def_ro("value_builder", &TaskContextT::value_builder)
        .def_ro("value_repository", &TaskContextT::value_repository)
        .def_ro("execution_repository", &TaskContextT::execution_repository)
        .def_ro("execution_builder", &TaskContextT::execution_builder)
        .def(
            "tuples",
            [](const TaskContextT& self, features::RelationIdentifier relation)
            { return tuples(self, features::Value<features::RelationTag>(features::relation_value(*self.value_repository, relation))); },
            "relation"_a,
            "The tuples of a relation of the value repository (a relation call argument's, a history's), each a list of objects.")
        .def(
            "tuples",
            [](const TaskContextT& self, const features::Value<features::RelationTag>& value) { return tuples(self, value); },
            "value"_a,
            "The tuples of a relation feature's value, as evaluate returns it, each a list of objects.")
        .def(
            "object",
            [](const TaskContextT& self, ygg::uint_t index)
            { return self.search_context->task->repository()->view(urd::index<tyr::formalism::Object>(index)); },
            "index"_a,
            "The task's object of this index (a register's object, as its row holds it).");
}

}  // namespace

void bind_task_context(nb::module_& m)
{
    bind_task_context_for_kind<tyr::GroundTag>(m, "Ground");
    bind_task_context_for_kind<tyr::LiftedTag>(m, "Lifted");
}

}  // namespace runir::kr
