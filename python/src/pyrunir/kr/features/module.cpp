// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/features/state_context.hpp"
#include "module.hpp"

#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <memory>
#include <nanobind/stl/shared_ptr.h>
#include <runir/kr/relational/syntax/repository.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/description_logic/semantics/denotation_repository.hpp>
#include <runir/kr/description_logic/semantics/state_evaluation_context.hpp>
#include <runir/kr/features/declarations.hpp>
#include <runir/kr/features/languages.hpp>
#include <runir/kr/features/syntax/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>
#include <tyr/planning/tasks/ground/task.hpp>
#include <tyr/planning/tasks/lifted/task.hpp>
#include <runir/kr/datalog/adaptors/semantics/evaluation.hpp>
#include <runir/kr/measures/adaptors/semantics/evaluation.hpp>
#include <runir/kr/relational/adaptors/semantics/evaluation.hpp>
#include <runir/kr/indexicals/adaptors/semantics/evaluation.hpp>
#include <runir/kr/features/semantics/state_evaluation_context.hpp>
#include <runir/kr/features/syntax/arity.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <runir/kr/features/syntax/syntactic_complexity.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::features
{

namespace
{

/// A state's context in every feature language, from its DL context: outside a module (no registers or arguments
/// bound), or in a module's state with its arguments and registers. Datalog features are read only in a module's run
/// (its programs' inputs are bound there): read here, they throw.
template<tyr::TaskKind Kind>
void bind_state_context(nb::module_& m, const char* name)
{
    using namespace nb::literals;
    using DescriptionLogicContext = runir::kr::description_logic::semantics::StateEvaluationContext<Kind>;
    using Context = runir::kr::python::StateContext<Kind>;
    using RelationalContext = runir::kr::relational::adaptors::Context<Kind>;
    constexpr auto description_logic_position = boost::mp11::mp_find<FeatureLanguages, DescriptionLogicTag>::value;
    nb::class_<Context>(m, name)
        .def(nb::new_(
                 [](DescriptionLogicContext description_logic_context)
                 {
                     auto relational_context = RelationalContext(description_logic_context.state(), description_logic_context.builder(), description_logic_context.denotation_repository());
                     auto measure_context = runir::kr::measures::adaptors::Context(description_logic_context.builder(), description_logic_context.denotation_repository());
                     auto arithmetic_context = runir::kr::arithmetic::adaptors::Context(description_logic_context.builder(), description_logic_context.denotation_repository());
                     auto propositional_context = runir::kr::propositional::adaptors::Context<Kind>(description_logic_context.state(), description_logic_context.builder(), description_logic_context.denotation_repository());
                     return Context(runir::kr::indexicals::adaptors::Context {},
                                    std::move(description_logic_context),
                                    std::move(relational_context),
                                    runir::kr::datalog::adaptors::Context {},
                                    std::move(measure_context),
                                    std::move(arithmetic_context),
                                    std::move(propositional_context));
                 }),
             "description_logic_context"_a,
             nb::keep_alive<0, 2>())
        .def(nb::new_(
                 [](DescriptionLogicContext description_logic_context,
                    runir::kr::TaskContext<Kind>& task_context,
                    runir::kr::description_logic::semantics::CallArgumentsView arguments,
                    runir::kr::description_logic::semantics::RegisterValuesView registers)
                 {
                     auto indexical_context = runir::kr::indexicals::adaptors::Context(task_context, description_logic_context.state(), arguments, registers);
                     auto measure_context = runir::kr::measures::adaptors::Context(description_logic_context.builder(), description_logic_context.denotation_repository());
                     auto relational_context = RelationalContext(description_logic_context.state(), description_logic_context.builder(), description_logic_context.denotation_repository());
                     auto arithmetic_context = runir::kr::arithmetic::adaptors::Context(description_logic_context.builder(), description_logic_context.denotation_repository());
                     auto propositional_context = runir::kr::propositional::adaptors::Context<Kind>(description_logic_context.state(), description_logic_context.builder(), description_logic_context.denotation_repository());
                     return Context(std::move(indexical_context),
                                    std::move(description_logic_context),
                                    std::move(relational_context),
                                    runir::kr::datalog::adaptors::Context {},
                                    std::move(measure_context),
                                    std::move(arithmetic_context),
                                    std::move(propositional_context));
                 }),
             "description_logic_context"_a,
             "task_context"_a,
             "arguments"_a,
             "registers"_a,
             nb::keep_alive<0, 2>(),
             nb::keep_alive<0, 3>(),
             nb::keep_alive<0, 4>(),
             nb::keep_alive<0, 5>())
        .def(
            "description_logic_context",
            [](Context& self) -> DescriptionLogicContext& { return self.template language_context<description_logic_position>(); },
            nb::rv_policy::reference_internal);
}

}  // namespace

void bind_module_definitions(nb::module_& m)
{
    using namespace nb::literals;
    using FeaturesRepository = runir::kr::features::Repository;
    // The identifier of an input of every language: the index of the feature bound to it.
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, FeatureCategories>>(
        [&]<typename Category>(boost::mp11::mp_identity<Category> /*category*/) { urd::python::bind_index<InputSlot<Category>>(m); });
    // A module's register and call argument positions.
    urd::python::bind_index<RegisterSlot>(m);
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, FeatureCategories>>(
        [&]<typename Category>(boost::mp11::mp_identity<Category> /*category*/) { urd::python::bind_index<ArgumentSlot<Category>>(m); });
    // The features over every language repository, each built by it over the planning repository.
    nb::class_<FeaturesRepository>(m, "Repository")
        .def(nb::new_([](const tyr::formalism::PlanningDomain& planning_domain) { return std::make_shared<FeaturesRepository>(planning_domain.repository()); }),
             "planning_domain"_a)
        .def(nb::new_([](const tyr::planning::Task<tyr::GroundTag>& task) { return std::make_shared<FeaturesRepository>(task.repository()); }), "ground_task"_a)
        .def(nb::new_([](const tyr::planning::Task<tyr::LiftedTag>& task) { return std::make_shared<FeaturesRepository>(task.repository()); }), "lifted_task"_a)
        .def("layer", &FeaturesRepository::layer)
        .def(
            "description_logic_repository",
            [](FeaturesRepository& self) -> auto& { return self.get<runir::kr::description_logic::Repository>(); },
            nb::rv_policy::reference_internal)
        .def(
            "expression_repository",
            [](FeaturesRepository& self) -> auto& { return self.get<runir::kr::relational::expression::Repository>(); },
            nb::rv_policy::reference_internal)
        .def(
            "datalog_repository", [](FeaturesRepository& self) -> auto& { return self.get<runir::kr::datalog::Repository>(); }, nb::rv_policy::reference_internal)
        .def(
            "indexicals_repository",
            [](FeaturesRepository& self) -> auto& { return self.get<runir::kr::indexicals::Repository>(); },
            nb::rv_policy::reference_internal)
        .def(
            "measures_repository",
            [](FeaturesRepository& self) -> auto& { return self.get<runir::kr::measures::Repository>(); },
            nb::rv_policy::reference_internal)
        .def(
            "arithmetic_repository",
            [](FeaturesRepository& self) -> auto& { return self.get<runir::kr::arithmetic::Repository>(); },
            nb::rv_policy::reference_internal)
        .def(
            "propositional_repository",
            [](FeaturesRepository& self) -> auto& { return self.get<runir::kr::propositional::Repository>(); },
            nb::rv_policy::reference_internal);
    bind_state_context<tyr::GroundTag>(m, "GroundStateContext");
    bind_state_context<tyr::LiftedTag>(m, "LiftedStateContext");

    auto repository = nb::borrow<RepositoryBinding>(nb::type<runir::kr::features::Repository>());
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, FeatureCategories>>(
        [&]<typename Category>(boost::mp11::mp_identity<Category> /*category*/)
        {
            urd::python::bind_record<Feature<Category>, runir::kr::features::Repository>(m);
            ygg::bind_insert<Feature<Category>>(repository);
        });
    m.def(
        "arity",
        [](const urd::index_view<Feature<RelationTag>, runir::kr::features::Repository>& feature) { return arity(feature); },
        nb::arg("feature"),
        "The arity of a relation feature's tuples.");
}

}  // namespace runir::kr::features
