// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/description_logic/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <memory>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/pair.h>
#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/vector.h>
#include <optional>
#include <pyrunir/kr/description_logic/evaluation_bindings.hpp>
#include <runir/kr/relational/syntax/repository.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/description_logic/semantics/builder.hpp>
#include <runir/kr/description_logic/semantics/call_arguments_view.hpp>
#include <runir/kr/description_logic/semantics/denotation_repository.hpp>
#include <runir/kr/description_logic/inputs/syntax/input_view.hpp>
#include <runir/kr/description_logic/semantics/constructor_view.hpp>
#include <runir/kr/description_logic/semantics/denotation_view.hpp>
#include <runir/kr/description_logic/syntax/formatter.hpp>
#include <runir/kr/description_logic/semantics/register_values_view.hpp>
#include <runir/kr/features/semantics/relations.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>
#include <tyr/planning/tasks/ground/task.hpp>
#include <tyr/planning/tasks/lifted/task.hpp>
#include <urd/python/bindings.hpp>
#include <urd/python/sequences/sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::description_logic
{

namespace
{

template<typename... Types>
void bind_constructors(nb::class_<Repository>& repository, boost::mp11::mp_list<Types...>)
{ (ygg::bind_insert<Types>(repository), ...); }

// A relation value's tuples, each a list of objects.
std::vector<std::vector<tyr::formalism::ObjectView>> tuples(const semantics::DenotationRepository& self,
                                                            const runir::kr::features::Value<runir::kr::features::RelationTag>& value)
{
    auto result = std::vector<std::vector<tyr::formalism::ObjectView>>();
    runir::kr::features::for_each_tuple(value,
                                        [&](const auto& tuple)
                                        {
                                            auto& objects = result.emplace_back();
                                            for (const auto element : tuple)
                                                objects.push_back(self.get<tyr::formalism::Repository>().view(
                                                    urd::index<tyr::formalism::Object>(static_cast<ygg::uint_t>(element))));
                                            return true;
                                        });
    return result;
}

}  // namespace

void bind_semantics_repositories(nb::module_& m)
{
    using DenotationRepository = semantics::DenotationRepository;
    // A register's or relation call argument's value: a relation of the relation repository.
    urd::python::bind_index<semantics::RelationSlot>(m);
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, boost::mp11::mp_list<semantics::CallArguments, semantics::RegisterValues>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/) { urd::python::bind_record<T, semantics::DenotationRepository>(m); });

    nb::class_<runir::kr::description_logic::semantics::Builder>(m, "Builder").def(nb::init<>());

    auto denotations = nb::class_<DenotationRepository>(m, "DenotationRepository")
                           .def(nb::new_([](const tyr::formalism::PlanningDomain& planning_domain)
                                         { return std::make_shared<DenotationRepository>(planning_domain.repository()); }),
                                nb::arg("planning_domain"))
                           .def("layer", &DenotationRepository::layer)
                           .def("relation_repository", nb::overload_cast<>(&DenotationRepository::relation_repository), nb::rv_policy::reference_internal)
                           .def(
                               "object",
                               [](const DenotationRepository& self, urd::index<tyr::formalism::Object> index) -> tyr::formalism::ObjectView
                               { return self.get<tyr::formalism::Repository>().view(index); },
                               nb::arg("index"))
                           .def(
                               "tuples",
                               [](const DenotationRepository& self, semantics::RelationIdentifier relation)
                               {
                                   // A register's or relation call argument's value: its tuples, each a list of objects.
                                   return tuples(self, runir::kr::features::Value<runir::kr::features::RelationTag>(
                                                           runir::kr::features::relation_value(self, relation)));
                               },
                               nb::arg("relation"))
                           .def(
                               "tuples",
                               [](const DenotationRepository& self, const runir::kr::features::Value<runir::kr::features::RelationTag>& value)
                               {
                                   // A relation feature's value, as evaluate returns it: its tuples, each a list of objects.
                                   return tuples(self, value);
                               },
                               nb::arg("value"));
    ygg::bind_insert<semantics::CallArguments>(denotations);
    ygg::bind_insert<semantics::RegisterValues>(denotations);

    runir::kr::python::bind_evaluation_storage(m);
    runir::kr::python::bind_state_evaluation_context<tyr::GroundTag>(m, "GroundStateEvaluationContext");
    runir::kr::python::bind_state_evaluation_context<tyr::LiftedTag>(m, "LiftedStateEvaluationContext");

    // Reached through a features repository (features.Repository.description_logic_repository), which builds it.
    auto repository = nb::class_<runir::kr::description_logic::Repository>(m, "Repository");
    repository.def("clear", &runir::kr::description_logic::Repository::clear).def("layer", &runir::kr::description_logic::Repository::layer);
    bind_constructors(repository, RepositoryTypes {});

}

}  // namespace runir::kr::description_logic
