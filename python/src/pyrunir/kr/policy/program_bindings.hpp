// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_POLICY_PROGRAM_BINDINGS_HPP_
#define PYRUNIR_KR_POLICY_PROGRAM_BINDINGS_HPP_

#include "pyrunir/kr/description_logic/conversions.hpp"
#include "pyrunir/kr/policy/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <memory>
#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/variant.h>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/policy/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/memory_state_data.hpp>
#include <runir/kr/policy/syntax/memory_state_view.hpp>
#include <runir/kr/policy/syntax/module_symbol_data.hpp>
#include <runir/kr/policy/syntax/module_symbol_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>
#include <tyr/planning/tasks/ground/task.hpp>
#include <tyr/planning/tasks/lifted/task.hpp>
#include <runir/kr/policy/syntax/rule_variant_data.hpp>
#include <runir/kr/policy/syntax/rule_variant_view.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

/// Bindings of the policy repository and its program records; the policy module calls them
/// with its own repository binding.
namespace runir::kr::python
{

namespace nb = nanobind;

template<runir::kr::policy::RecordRepository Repository>
void bind_repository(nb::module_& /*m*/, nb::class_<Repository>& repository)
{
    using namespace nb::literals;
    repository
        .def(nb::new_([](const tyr::formalism::PlanningDomain& planning_domain) { return std::make_shared<Repository>(planning_domain.repository()); }),
             "planning_domain"_a)
        .def(nb::new_([](const tyr::planning::Task<tyr::GroundTag>& task) { return std::make_shared<Repository>(task.repository()); }), "ground_task"_a)
        .def(nb::new_([](const tyr::planning::Task<tyr::LiftedTag>& task) { return std::make_shared<Repository>(task.repository()); }), "lifted_task"_a)
        .def("clear", &Repository::clear)
        .def("layer", &Repository::layer)
        .def(
            "features_repository",
            [](Repository& self) -> auto& { return self.template get<runir::kr::features::Repository>(); },
            nb::rv_policy::reference_internal);
}

/// The memory states, module symbols and rule variants: bind_record of each, and its insertion into the policy
/// repository.
inline void bind_program_records(nb::module_& m, nb::class_<runir::kr::policy::Repository>& repository)
{
    using Repository = runir::kr::policy::Repository;
    boost::mp11::mp_for_each<
        boost::mp11::mp_transform<boost::mp11::mp_identity,
                                  boost::mp11::mp_list<runir::kr::policy::MemoryState, runir::kr::policy::ModuleSymbol, runir::kr::policy::RuleVariant>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
        {
            urd::python::bind_record<T, Repository>(m);
            ygg::bind_insert<T>(repository);
        });
}

}  // namespace runir::kr::python

#endif
