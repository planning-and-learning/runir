// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "bindings.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11.hpp>
#include <memory>
#include <nanobind/stl/shared_ptr.h>
#include <runir/kr/classifier/syntax/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>
#include <tyr/planning/tasks/ground/task.hpp>
#include <tyr/planning/tasks/lifted/task.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::classifier
{

void bind_module_definitions(nb::module_& m)
{
    using namespace nb::literals;
    auto repository = nb::class_<Repository>(m, "Repository");
    repository
        .def(nb::new_([](const tyr::formalism::PlanningDomain& planning_domain) { return std::make_shared<Repository>(planning_domain.repository()); }),
             "planning_domain"_a)
        .def(nb::new_([](const tyr::planning::Task<tyr::GroundTag>& task) { return std::make_shared<Repository>(task.repository()); }), "ground_task"_a)
        .def(nb::new_([](const tyr::planning::Task<tyr::LiftedTag>& task) { return std::make_shared<Repository>(task.repository()); }), "lifted_task"_a)
        .def("clear", &Repository::clear)
        .def("layer", &Repository::layer)
        .def("features_repository", [](Repository& self) -> auto& { return self.get<runir::kr::features::Repository>(); }, nb::rv_policy::reference_internal);
    bind_classifier_literal(m);
    bind_classifier_clause(m);
    bind_classifier(m);
    bind_parser(m);
    bind_classifier_factory(m);
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, RepositoryTypes>>([&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
                                                                                                   { ygg::bind_insert<T>(repository); });
}

}  // namespace runir::kr::classifier
