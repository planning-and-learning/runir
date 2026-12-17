// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/features/state_context.hpp"
#include "pyrunir/kr/description_logic/conversions.hpp"
#include "pyrunir/kr/policy/bindings.hpp"
#include "pyrunir/kr/policy/conversions.hpp"
#include "pyrunir/module.hpp"
#include "runir/kr/description_logic/syntax/datas.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/evaluation.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"

#include <concepts>
#include <functional>
#include <nanobind/stl/chrono.h>
#include <nanobind/stl/function.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/pair.h>
#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/string_view.h>
#include <nanobind/stl/variant.h>
#include <nanobind/stl/vector.h>
#include <span>
#include <vector>
#include <optional>
#include <runir/kr/datalog/outputs/semantics/evaluation.hpp>
#include <runir/kr/measures/outputs/semantics/evaluation.hpp>
#include <runir/kr/relational/outputs/semantics/evaluation.hpp>
#include <runir/kr/indexicals/outputs/semantics/evaluation.hpp>
#include <runir/kr/relational/syntax/repository.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/features/semantics/value_repository.hpp>
#include <runir/kr/description_logic/semantics/incremental/evaluation_decl.hpp>
#include <runir/kr/features/declarations.hpp>
#include <runir/kr/features/languages.hpp>
#include <runir/kr/features/semantics/evaluation.hpp>
#include "runir/kr/policy/semantics/successor_expander_impl.hpp"
#include <runir/kr/policy/semantics/evaluation_environment.hpp>
#include <runir/kr/policy/syntax/formatter.hpp>
#include <runir/kr/policy/semantics/program_executor.hpp>
#include <runir/kr/classifier/syntax/repository.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/policy/semantics/labeled_node.hpp>
#include <runir/kr/task_context.hpp>
#include <string>
#include <tyr/planning/declarations.hpp>
#include <urd/dot.hpp>
#include <urd/python/bindings.hpp>
#include <urd/python/graphs.hpp>
#include <type_traits>
#include <utility>
#include <vefr/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::policy
{

namespace
{

/// `evaluate(feature, context)` over a context of type Context: a standalone StateContext, or a module's (an
/// EvaluationEnvironment's).
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename Context>
void bind_feature_evaluation(nb::module_& m)
{
    using namespace nb::literals;
    using FeatureView = urd::index_view<runir::kr::features::Feature<FeatureTag>, runir::kr::features::Repository>;

    const auto evaluate = [](const FeatureView& feature, Context& context) { return runir::kr::features::evaluate<Kind>(feature, context); };
    // A relation is a view into the context's storage, which it keeps alive; a bool or a number is a value.
    if constexpr (std::same_as<FeatureTag, runir::kr::features::RelationTag>)
        m.def("evaluate", evaluate, "feature"_a, "context"_a, nb::keep_alive<0, 2>());
    else
        m.def("evaluate", evaluate, "feature"_a, "context"_a);
}

void bind_choice(nb::module_& m)
{
    using Choice = detail::Choice;
    // A binding is the tuple a register is bound to: its objects' indices.
    const auto tuple = [](std::span<const ygg::Value> values)
    {
        auto result = std::vector<ygg::uint_t>();
        for (const auto value : values)
            result.push_back(static_cast<ygg::uint_t>(value));
        return result;
    };
    nb::class_<Choice>(m, "Choice")
        .def_prop_ro("rule", &Choice::rule, nb::keep_alive<0, 1>())
        .def_prop_ro("bindings",
                     [tuple](const Choice& self)
                     {
                         auto result = std::vector<std::vector<ygg::uint_t>>();
                         for (std::size_t position = 0; position < self.count(); ++position)
                             result.push_back(tuple(self.bindings().at(position)));
                         return result;
                     })
        .def("exhausted", &Choice::exhausted)
        .def("count", &Choice::count)
        .def("current",
             [tuple](const Choice& self)
             {
                 if (self.exhausted())
                     throw nb::index_error("Choice is exhausted.");
                 return tuple(self.current());
             })
        .def("advance",
             [](Choice& self)
             {
                 if (self.exhausted())
                     throw nb::index_error("Choice is exhausted.");
                 self.advance();
             });
}

template<tyr::TaskKind Kind>
void bind_execution_types(nb::module_& m, const char* prefix)
{
    using namespace nb::literals;
    using StateView = ProgramStateView<Kind>;
    using Graph = policy::ProgramProofGraph<Kind>;
    using Results = ProgramProofResults<Kind>;
    using Options = ProgramSearchOptions<Kind>;
    using Step = policy::ProgramStep<Kind>;
    using Expander = SuccessorExpander<Kind>;
    // Standalone Python evaluation returns the registered contexts with interned results.
    using Environment = EvaluationEnvironment<Kind, runir::kr::features::FullEvaluationTag>;

    // Registered without methods so Python can hold and pass these handles.
    const auto execution_repository = nb::class_<policy::ExecutionRepository<Kind>>(m, (std::string(prefix) + "ExecutionRepository").c_str());
    const auto execution_builder = nb::class_<ExecutionBuilder<Kind>>(m, (std::string(prefix) + "ExecutionBuilder").c_str());

    nb::class_<Environment>(m, (std::string(prefix) + "EvaluationEnvironment").c_str())
        .def(nb::init<runir::kr::TaskContext<Kind>&, ProgramView>(), "task_context"_a, "program"_a, nb::keep_alive<1, 2>(), nb::keep_alive<1, 3>())
        .def("make_state_context",
             &Environment::template make_state_context<StateView>,
             "task_context"_a,
             "program_state"_a,
             nb::keep_alive<0, 1>(),
             nb::keep_alive<0, 2>(),
             nb::keep_alive<0, 3>())
        .def("reset_source", &Environment::reset_source)
        .def("reset_target", &Environment::reset_target)
        .def(
            "description_logic_caches",
            [](Environment& self) -> auto& { return self.evaluation().template language<runir::kr::features::DescriptionLogicTag>().caches(); },
            nb::rv_policy::reference_internal)
        .def(
            "description_logic_target_caches",
            [](Environment& self) -> auto& { return self.evaluation().template language<runir::kr::features::DescriptionLogicTag>().target_caches(); },
            nb::rv_policy::reference_internal);

    // A module's state context, as the environment makes it: its DL context evaluates the module's features in the
    // environment's graph (valid until the environment enters another state).
    using ModuleStateContext = std::remove_cvref_t<decltype(std::declval<Environment&>().make_state_context(std::declval<runir::kr::TaskContext<Kind>&>(), std::declval<StateView>()))>;
    nb::class_<ModuleStateContext>(m, (std::string(prefix) + "ModuleStateContext").c_str());

    using StateContext = runir::kr::python::StateContext<Kind>;
    bind_feature_evaluation<Kind, runir::kr::features::RelationTag, StateContext>(m);
    bind_feature_evaluation<Kind, runir::kr::features::BooleanTag, StateContext>(m);
    bind_feature_evaluation<Kind, runir::kr::features::NumericalTag, StateContext>(m);
    bind_feature_evaluation<Kind, runir::kr::features::RelationTag, ModuleStateContext>(m);
    bind_feature_evaluation<Kind, runir::kr::features::BooleanTag, ModuleStateContext>(m);
    bind_feature_evaluation<Kind, runir::kr::features::NumericalTag, ModuleStateContext>(m);

    // The control records (no task kind) are bound once, before the kinds (bind_program_executor). The planning state
    // of a program state: the registered state, not the index its record holds.
    urd::python::bind_record<ProgramState<Kind>, policy::ExecutionRepository<Kind>>(m);

    urd::python::bind_data<policy::ProgramProofVertexLabel<Kind>>(m);

    {
        auto graph = nb::class_<Graph>(m, (std::string(prefix) + "ProgramProofGraph").c_str());
        urd::python::bind_graph(graph);
        vefr::python::bind_algorithms(graph, vefr::python::one_color, urd::vertex_data, urd::edge_data);
    }

    nb::class_<Results>(m, (std::string(prefix) + "ProgramProofResults").c_str())
        .def_ro("status", &Results::status)
        .def_ro("graph", &Results::graph, nb::keep_alive<0, 1>())
        .def_ro("plan", &Results::plan, nb::rv_policy::reference_internal)
        .def_ro("deadend_states", &Results::deadend_states)
        .def_ro("open_states", &Results::open_states)
        .def_ro("statistics", &Results::statistics)
        .def("is_successful", &Results::is_successful);

    nb::class_<Options>(m, (std::string(prefix) + "ProgramSearchOptions").c_str())
        .def(nb::init<>())
        .def_rw("start_state", &Options::start_state, nb::for_setter(nb::keep_alive<1, 2>()))
        .def_rw("universal", &Options::universal)
        .def_rw("and_backtracking", &Options::and_backtracking)
        .def_rw("throw_on_cycle", &Options::throw_on_cycle)
        .def_rw("classifier", &Options::classifier, nb::for_setter(nb::keep_alive<1, 2>()))
        .def_rw("max_num_states", &Options::max_num_states)
        .def_rw("max_time", &Options::max_time)
        .def_rw("state_memorization", &Options::state_memorization)
        .def_rw("evaluation", &Options::evaluation);

    nb::class_<Step>(m, (std::string(prefix) + "ProgramExecutionStep").c_str())
        .def_prop_ro("status", &Step::status_name)
        .def_ro("target", &Step::target)
        .def_ro("state_transition", &Step::state_transition)
        .def_ro("rule", &Step::rule)
        .def_ro("planning_successor", &Step::planning_successor, nb::rv_policy::reference_internal);

    nb::class_<Expander>(m, (std::string(prefix) + "SuccessorExpander").c_str())
        .def(nb::init<runir::kr::TaskContextPtr<Kind>, ProgramView>(), "task_context"_a, "program"_a)
        .def("initial_state", &Expander::initial_state, "state"_a)
        .def(
            "for_each_successor",
            [](Expander& self,
               StateView state,
               ProgramSearchStatistics& statistics,
               const nb::typed<nb::callable, bool(std::variant<Step, detail::Choice>)>& emit,
               const std::function<bool()>& stop)
            {
                const auto owner = nb::cast(&self, nb::rv_policy::reference);
                // Steps borrow the expander's own repositories and pools: each keeps the expander alive.
                const auto keep_expander = nb::cpp_function([](nb::object value, nb::handle) { return value; }, nb::keep_alive<0, 2>());
                return self.for_each_successor(
                    state,
                    statistics,
                    [&]<typename Expansion>(Expansion expansion)
                    {
                        // Steps also borrow: their planning successors are states of the expander's repository.
                        return nb::cast<bool>(emit(keep_expander(nb::cast(std::move(expansion)), owner)));
                    },
                    stop);
            },
            "state"_a,
            "statistics"_a,
            "emit"_a,
            "stop"_a)
        .def("apply_choice", &Expander::template apply_choice<StateView>, "state"_a, "choice"_a, "statistics"_a)
        // A planning successor comes from Python as tyr holds one: a successor's labeled node (its label interned, its state
        // registered), or a step's packed one.
        .def(
            "matching_rule",
            [](Expander& self, ProgramStateView<Kind> state, const tyr::planning::SuccessorBuilderView<tyr::DeterministicTag, Kind>& successor)
            { return self.matching_rule(state, policy::LabeledNode<Kind>(successor, self.task_context()->search_context->builder)); },
            "state"_a,
            "successor"_a)
        .def(
            "matching_rule",
            [](Expander& self, ProgramStateView<Kind> state, const tyr::planning::OwnedSuccessorBuilderView<tyr::DeterministicTag, Kind>& successor)
            { return self.matching_rule(state, policy::LabeledNode<Kind>(successor, self.task_context()->search_context->builder)); },
            "state"_a,
            "successor"_a)
        .def(
            "apply",
            [](Expander& self, StateView state, RuleVariantView rule) { return self.apply(state, rule); },
            "state"_a,
            "rule"_a)
        .def(
            "apply",
            [](Expander& self, StateView state, RuleVariantView rule, const tyr::planning::SuccessorBuilderView<tyr::DeterministicTag, Kind>& successor)
            { return self.apply(state, rule, policy::LabeledNode<Kind>(successor, self.task_context()->search_context->builder)); },
            "state"_a,
            "rule"_a,
            "successor"_a)
        .def(
            "apply",
            [](Expander& self, StateView state, RuleVariantView rule, const tyr::planning::OwnedSuccessorBuilderView<tyr::DeterministicTag, Kind>& successor)
            { return self.apply(state, rule, policy::LabeledNode<Kind>(successor, self.task_context()->search_context->builder)); },
            "state"_a,
            "rule"_a,
            "successor"_a);
}

}  // namespace

void bind_program_executor(nb::module_& m)
{
    using namespace nb::literals;
    nb::enum_<StateMemorization>(m, "StateMemorization")
        .value("NONE", StateMemorization::NONE)
        .value("CHOICE", StateMemorization::CHOICE)
        .value("ALL", StateMemorization::ALL);

    nb::enum_<FeatureEvaluation>(m, "FeatureEvaluation").value("FULL", FeatureEvaluation::FULL).value("DELTA", FeatureEvaluation::DELTA);

    bind_choice(m);

    nb::class_<ProgramSearchStatistics>(m, "ProgramSearchStatistics")
        .def(nb::init<>())
        .def_ro("num_expanded", &ProgramSearchStatistics::num_expanded)
        .def_ro("num_generated", &ProgramSearchStatistics::num_generated)
        .def_ro("num_backtracks", &ProgramSearchStatistics::num_backtracks)
        .def_ro("choice_depth", &ProgramSearchStatistics::choice_depth)
        .def_ro("choice_width", &ProgramSearchStatistics::choice_width);

    urd::python::bind_data<policy::ProgramProofEdgeLabel>(m);

    // Registered without methods so Python can hold and pass these handles.
    static_cast<void>(nb::class_<ControlRepository>(m, "ControlRepository"));
    static_cast<void>(nb::class_<ControlBuilder>(m, "ControlBuilder"));
    urd::python::bind_record<ModuleState, ControlRepository>(m);
    urd::python::bind_record<CallStack, ControlRepository>(m);
    urd::python::bind_record<Histories, ControlRepository>(m);
    bind_execution_types<tyr::GroundTag>(m, "Ground");
    bind_execution_types<tyr::LiftedTag>(m, "Lifted");

    m.def("find_ground_solution", &find_solution<tyr::GroundTag>, nb::call_guard<nb::gil_scoped_release>(), "task_context"_a, "program"_a, "options"_a);
    m.def("find_lifted_solution", &find_solution<tyr::LiftedTag>, nb::call_guard<nb::gil_scoped_release>(), "task_context"_a, "program"_a, "options"_a);
}

}  // namespace runir::kr::policy
