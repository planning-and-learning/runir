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
#include <runir/kr/features/semantics/value_builder.hpp>
#include <runir/kr/features/semantics/value_repository.hpp>
#include <runir/kr/description_logic/inputs/syntax/input_view.hpp>
#include <runir/kr/description_logic/semantics/constructor_view.hpp>
#include <runir/kr/description_logic/syntax/formatter.hpp>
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

}  // namespace

void bind_semantics_repositories(nb::module_& m)
{
    runir::kr::python::bind_evaluation_storage(m);
    runir::kr::python::bind_state_evaluation_context<tyr::GroundTag>(m, "GroundStateEvaluationContext");
    runir::kr::python::bind_state_evaluation_context<tyr::LiftedTag>(m, "LiftedStateEvaluationContext");

    // Reached through a features repository (features.Repository.description_logic_repository), which builds it.
    auto repository = nb::class_<runir::kr::description_logic::Repository>(m, "Repository");
    repository.def("clear", &runir::kr::description_logic::Repository::clear).def("layer", &runir::kr::description_logic::Repository::layer);
    bind_constructors(repository, RepositoryTypes {});

}

}  // namespace runir::kr::description_logic
