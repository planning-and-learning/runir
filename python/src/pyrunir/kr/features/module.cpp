// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include <runir/kr/features/semantics/evaluation.hpp>
#include "module.hpp"

#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <memory>
#include <nanobind/stl/optional.h>
#include <optional>
#include <runir/kr/features/semantics/evaluator.hpp>
#include <runir/kr/task_context.hpp>
#include <nanobind/stl/shared_ptr.h>
#include <runir/kr/relational/syntax/repository.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/features/semantics/value_repository.hpp>
#include <runir/kr/features/declarations.hpp>
#include <runir/kr/features/languages.hpp>
#include <runir/kr/features/syntax/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>
#include <tyr/planning/tasks/ground/task.hpp>
#include <tyr/planning/tasks/lifted/task.hpp>
#include <runir/kr/datalog/outputs/semantics/evaluation.hpp>
#include <runir/kr/measures/outputs/semantics/evaluation.hpp>
#include <runir/kr/relational/outputs/semantics/evaluation.hpp>
#include <runir/kr/indexicals/outputs/semantics/evaluation.hpp>
#include <runir/kr/arithmetic/outputs/semantics/evaluation.hpp>
#include <runir/kr/propositional/outputs/semantics/evaluation.hpp>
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

/// A context: a planning state and a scope, made by an evaluator (make_context); it keeps its evaluator alive.
template<tyr::TaskKind Kind>
void bind_context(nb::module_& m, const char* name)
{
    using Context = runir::kr::features::Context<Kind>;
    nb::class_<Context>(m, name, "A planning state and a scope (arguments and registers), made by an evaluator.").def("identifier", &Context::identifier);
}

/// An evaluator of a task: it holds every language's units; make_context(state[, arguments, registers]).
template<tyr::TaskKind Kind, EvaluationModeTag Mode>
void bind_evaluator(nb::module_& m, const char* name)
{
    using namespace nb::literals;
    using Evaluator = runir::kr::features::Evaluator<Kind, Mode>;
    using State = tyr::planning::StateBuilderView<Kind>;
    nb::class_<Evaluator>(m, name, "Evaluates features of every language together, over the contexts it makes.")
        .def(
            "__init__",
            [](Evaluator* self, runir::kr::TaskContext<Kind>& task_context)
            { new (self) Evaluator(*task_context.search_context->state_repository, *task_context.value_repository); },
            "task_context"_a,
            nb::keep_alive<1, 2>())
        .def(
            "make_context",
            [](Evaluator& self, const State& state) { return self.make_context(state); },
            "state"_a,
            nb::keep_alive<0, 1>(),
            nb::keep_alive<0, 2>())
        .def(
            "make_context",
            [](Evaluator& self, const State& state, runir::kr::features::ValueRowView arguments, runir::kr::features::ValueRowView registers)
            { return self.make_context(state, arguments, registers); },
            "state"_a,
            "arguments"_a,
            "registers"_a,
            nb::keep_alive<0, 1>(),
            nb::keep_alive<0, 2>(),
            nb::keep_alive<0, 3>(),
            nb::keep_alive<0, 4>());
}

/// evaluate(feature, context) and change(feature, context) of a feature of a category: a relation is a view into the
/// evaluator's storage (valid until its unit is read in another context), a bool or a number a value; a change is a
/// relation's delta, or whether a bool or a number changed, None where it is not known.
template<tyr::TaskKind Kind, FeatureTag Category>
void bind_feature_evaluation(nb::module_& m)
{
    using namespace nb::literals;
    using FeatureView = urd::index_view<Feature<Category>, runir::kr::features::Repository>;
    using Context = runir::kr::features::Context<Kind>;
    const auto evaluate_feature = [](const FeatureView& feature, const Context& context) { return runir::kr::features::evaluate<Kind>(feature, context); };
    if constexpr (std::same_as<Category, RelationTag>)
    {
        m.def("evaluate", evaluate_feature, "feature"_a, "context"_a, nb::keep_alive<0, 2>());
        m.def(
            "change",
            [](const FeatureView& feature, const Context& context) -> const incremental::Delta<RelationTag>*
            {
                const auto change = runir::kr::features::change<Kind>(feature, context);
                if (!change)
                    return nullptr;
                return *change;
            },
            "feature"_a,
            "context"_a,
            nb::rv_policy::reference,
            nb::keep_alive<0, 2>());
    }
    else
    {
        m.def("evaluate", evaluate_feature, "feature"_a, "context"_a);
        m.def(
            "change",
            [](const FeatureView& feature, const Context& context) -> std::optional<bool>
            {
                const auto change = runir::kr::features::change<Kind>(feature, context);
                if (!change)
                    return std::nullopt;
                return change->changed;
            },
            "feature"_a,
            "context"_a);
    }
}

}  // namespace

void bind_module_definitions(nb::module_& m)
{
    using namespace nb::literals;
    using FeaturesRepository = runir::kr::features::Repository;
    bind_values(m);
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
            "atoms_repository", [](FeaturesRepository& self) -> auto& { return self.get<runir::kr::atoms::Repository>(); }, nb::rv_policy::reference_internal)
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
    bind_context<tyr::GroundTag>(m, "GroundContext");
    bind_context<tyr::LiftedTag>(m, "LiftedContext");
    bind_evaluator<tyr::GroundTag, FullEvaluationTag>(m, "GroundEvaluator");
    bind_evaluator<tyr::LiftedTag, FullEvaluationTag>(m, "LiftedEvaluator");
    bind_evaluator<tyr::GroundTag, DeltaEvaluationTag>(m, "GroundDeltaEvaluator");
    bind_evaluator<tyr::LiftedTag, DeltaEvaluationTag>(m, "LiftedDeltaEvaluator");

    auto repository = nb::borrow<RepositoryBinding>(nb::type<runir::kr::features::Repository>());
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, FeatureCategories>>(
        [&]<typename Category>(boost::mp11::mp_identity<Category> /*category*/)
        {
            urd::python::bind_record<Feature<Category>, runir::kr::features::Repository>(m);
            ygg::bind_insert<Feature<Category>>(repository);
            bind_feature_evaluation<tyr::GroundTag, Category>(m);
            bind_feature_evaluation<tyr::LiftedTag, Category>(m);
        });
    m.def(
        "arity",
        [](const urd::index_view<Feature<RelationTag>, runir::kr::features::Repository>& feature) { return arity(feature); },
        nb::arg("feature"),
        "The arity of a relation feature's tuples.");
}

}  // namespace runir::kr::features
