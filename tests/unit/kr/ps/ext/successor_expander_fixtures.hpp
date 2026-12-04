// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_TESTS_EXT_SUCCESSOR_EXPANDER_FIXTURES_HPP_
#define RUNIR_TESTS_EXT_SUCCESSOR_EXPANDER_FIXTURES_HPP_

#include "fixtures.hpp"
#include "module_fixtures.hpp"
#include "planning_fixtures.hpp"
#include "record_copy.hpp"
#include "state_builders.hpp"
#include "successor_fixtures.hpp"
#include "tyr/formalism/planning/environment_actions.hpp"

#include <algorithm>
#include <array>
#include <concepts>
#include <filesystem>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <runir/datasets/successors.hpp>
#include <runir/kr/database/syntax/query_repository.hpp>
#include <runir/kr/dl/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/ps/execution_repository.hpp>
#include <runir/kr/ps/ext/detail/rule_evaluation/context.hpp>
#include <runir/kr/ps/ext/detail/successor_expander_impl.hpp>
#include <runir/kr/ps/ext/dl/parser.hpp>
#include <runir/kr/ps/ext/execution_data.hpp>
#include <runir/kr/ps/ext/execution_storage.hpp>
#include <runir/kr/ps/ext/formatter.hpp>
#include <runir/kr/ps/ext/program_executor.hpp>
#include <runir/kr/ps/ext/repository.hpp>
#include <runir/kr/ps/rule_evaluator_concepts.hpp>
#include <runir/kr/task_context.hpp>
#include <set>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <tyr/planning/successors/successor_generator.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>

namespace runir::tests
{

/// A planning state being built, read through its task's state repository.
template<tyr::TaskKind Kind>
using StateBuilder = urd::builder<tyr::planning::State<Kind>, tyr::planning::StateRepository<Kind>>;

/// A child's builder, where it holds one (a transient storage's states hold their planning state, activation and
/// registers built).
template<typename T, typename C, typename K>
auto& built_of(urd::basic_child<T, C, K>& child)
{ return urd::built(child); }

/// A program state's memory state (interned, as its activation holds it in either form).
template<typename S>
auto memory_state_of(const S& state)
{
    return urd::visit_view(state.module_state(), [](const auto& activation) { return urd::interned_view(activation.memory_state()); });
}

/// A stored program state's planning state, as built.
template<typename P>
auto& built_state(P& program_state)
{ return built_of(program_state.state); }

/// A stored program state's registers, as built (in its activation, as built).
template<typename P>
auto& built_registers(P& program_state)
{ return built_of(built_of(program_state.module_state).registers); }

inline auto create_register(kr::ps::ext::Repository& repository, const std::string& name, ygg::uint_t identifier)
{
    auto data = urd::data<kr::dl::Register<kr::dl::ConceptTag>>(name, kr::dl::RegisterIdentifier<kr::dl::ConceptTag>(identifier));
    return repository.template get<runir::kr::dl::ConstructorRepository>().insert(data).first;
}

template<typename FeatureTag, kr::dl::CategoryTag Category>
auto create_feature(kr::ps::ext::Repository& repository, urd::index<kr::dl::Constructor<Category>> expression, const std::string& name)
{
    auto concrete_data = urd::data<kr::ps::ConcreteFeature<kr::ExtFamilyTag, FeatureTag>>(expression, name);
    const auto concrete = repository.insert(concrete_data).first;
    auto feature_data = urd::data<kr::ps::Feature<kr::ExtFamilyTag, FeatureTag>>(concrete.index());
    return repository.insert(feature_data).first;
}

inline auto create_concept_feature(kr::ps::ext::Repository& repository, urd::index<kr::dl::Constructor<kr::dl::ConceptTag>> expression, const std::string& name)
{ return create_feature<kr::dl::ConceptTag>(repository, expression, name); }

template<tyr::TaskKind Kind>
auto create_task_context(const std::filesystem::path& domain, const std::filesystem::path& task_file)
{
    datasets::TaskSearchContextPtr<Kind> search_context;
    if constexpr (std::same_as<Kind, tyr::GroundTag>)
        search_context = make_ground_context(domain, task_file);
    else
        search_context = make_lifted_context(domain, task_file);
    return kr::TaskContext<Kind>::create(kr::DomainContext::create(search_context->task->domain()), search_context);
}

template<tyr::TaskKind Kind>
void expect_initial_program_state_uses_expander_repository()
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    auto task_context = create_task_context<Kind>(domain, task_file);
    auto dl_repository = task_context->domain_context->ext_repository->template get_ptr<runir::kr::dl::ConstructorRepository>();
    auto repository = task_context->domain_context->ext_repository;
    const auto entry = create_memory_state(*repository, "entry");
    const auto module_ = create_module(*repository, "module", entry, { entry });
    const auto program = create_program(*repository, module_, { module_ });
    auto expander = kr::ps::ext::SuccessorExpander<Kind>(task_context, program);
    const auto planning_node = initial_planning_node(expander);
    const auto state = expander.initial_state(planning_node.state());

    task_context.reset();
    repository.reset();
    dl_repository.reset();
    EXPECT_EQ(state.module_state().mod().symbol().name(), "module");
    EXPECT_EQ(state.module_state().memory_state().name(), "entry");
    EXPECT_FALSE(state.call_stack());
}

template<tyr::TaskKind Kind>
void expect_module_return_preserves_callee_planning_state()
{
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/ps/ext/choose";
    const auto context = create_task_context<Kind>(directory / "domain.pddl", directory / "task.pddl");
    const auto program = kr::ps::ext::dl::parse_program(R"(
(:program (:entry caller)
  (:module (:symbol caller) (:arguments) (:registers (:concept saved))
    (:entry save) (:memory save call returned)
    (:features (:concept (:symbol Goal) (:expression (c_atomic_goal "at" true))))
    (:rules
      (:rule (:symbol save-goal) (:expression (:source-memory save) (:target-memory call)
        (:load (:conditions) (:concept Goal) (:register (:concept saved)))))
      (:rule (:symbol call) (:expression (:source-memory call) (:target-memory returned)
        (:call (:conditions) (:callee callee) (:arguments Goal))))))
  (:module (:symbol callee) (:arguments (:concept desired)) (:registers)
    (:entry call) (:memory call returned)
    (:features (:concept (:symbol Here) (:expression (c_atomic_state "at"))))
    (:rules (:rule (:symbol call) (:expression (:source-memory call) (:target-memory returned)
      (:call (:conditions) (:callee leaf) (:arguments Here))))))
  (:module (:symbol leaf) (:arguments (:concept origin)) (:registers)
    (:entry move) (:memory move done)
    (:features
      (:concept (:symbol Here) (:expression (c_argument origin)))
      (:concept (:symbol Candidates) (:expression (c_atomic_state "candidate"))))
    (:rules (:rule (:symbol move) (:expression (:source-memory move) (:target-memory done)
      (:do (:conditions) (:action "move") (:arguments Here Candidates) (:effects)))))))
)",
                                                        context->search_context->task->domain().domain(),
                                                        *context->domain_context->ext_repository);
    auto expander = kr::ps::ext::SuccessorExpander<Kind>(context, program);
    const auto planning_node = initial_planning_node(expander);
    const auto initial = expander.initial_state(planning_node.state());
    EXPECT_FALSE(initial.call_stack());
    const auto loads = collect_steps(expander, initial);
    ASSERT_EQ(loads.size(), 1);
    const auto calls = collect_steps(expander, loads.front().get_target());
    ASSERT_EQ(calls.size(), 1);
    const auto callee = calls.front().get_target();
    const auto suspended = callee.call_stack();
    ASSERT_TRUE(suspended);
    EXPECT_FALSE(suspended->caller());
    const auto nested_calls = collect_steps(expander, callee);
    ASSERT_EQ(nested_calls.size(), 1);
    const auto leaf = nested_calls.front().get_target();
    const auto suspended_callee = leaf.call_stack();
    ASSERT_TRUE(suspended_callee);
    EXPECT_EQ(suspended_callee->caller(), suspended);
    EXPECT_NE(leaf.module_state().arguments(), callee.module_state().arguments());
    const auto moves = collect_steps(expander, leaf);
    ASSERT_EQ(moves.size(), 2);
    for (const auto& move : moves)
    {
        const auto moved = move.get_target();
        ASSERT_TRUE(move.planning_successor);
        ASSERT_NE(moved.state().index(), initial.state().index());
        EXPECT_EQ(move.planning_successor->node().state(), kr::ps::ext::planning_state(moved).pack());
        const auto returns = collect_steps(expander, moved);
        ASSERT_EQ(returns.size(), 1);
        EXPECT_EQ(returns.front().status, kr::ps::ProgramOutcome::RESTORED_CALLER);
        EXPECT_FALSE(returns.front().planning_successor);
        const auto returned = returns.front().get_target();
        EXPECT_EQ(returned.state().index(), moved.state().index());
        EXPECT_EQ(returned.module_state().mod(), suspended_callee->module_state().mod());
        EXPECT_EQ(returned.module_state().memory_state(), suspended_callee->module_state().memory_state());
        EXPECT_EQ(returned.module_state().registers(), suspended_callee->module_state().registers());
        EXPECT_EQ(returned.module_state().arguments(), callee.module_state().arguments());
        EXPECT_EQ(returned.call_stack(), suspended);

        const auto outer_returns = collect_steps(expander, returned);
        ASSERT_EQ(outer_returns.size(), 1);
        EXPECT_EQ(outer_returns.front().status, kr::ps::ProgramOutcome::RESTORED_CALLER);
        EXPECT_FALSE(outer_returns.front().planning_successor);
        const auto caller = outer_returns.front().get_target();
        EXPECT_EQ(caller.state().index(), moved.state().index());
        EXPECT_EQ(caller.module_state().mod(), suspended->module_state().mod());
        EXPECT_EQ(caller.module_state().memory_state(), suspended->module_state().memory_state());
        EXPECT_EQ(caller.module_state().registers(), suspended->module_state().registers());
        EXPECT_EQ(caller.module_state().arguments(), suspended->module_state().arguments());
        EXPECT_FALSE(caller.call_stack());
    }
    EXPECT_EQ(callee.state().index(), initial.state().index());
}

template<tyr::TaskKind Kind>
void expect_borrowed_query_evaluation()
{
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/ps/ext/choose";
    const auto task_context = create_task_context<Kind>(directory / "domain.pddl", directory / "task.pddl");
    auto& repository = *task_context->domain_context->ext_repository;
    auto& search = *task_context->search_context;
    const auto module_ = kr::ps::ext::dl::parse_module(
        R"((:module (:symbol queries) (:arguments) (:registers)
            (:entry source) (:memory source)
            (:features (:query (:symbol At) (:expression (q_rename (location) (q_atomic_state "at" (x))))))
            (:rules)))",
        search.task->domain().domain(),
        repository);
    const auto program = create_program(repository, module_, { module_ });
    const auto initial = runir::datasets::initial_node(search);
    auto expander = kr::ps::ext::SuccessorExpander<Kind>(task_context, program);
    const auto planning_node = initial_planning_node(expander);
    const auto state = expander.initial_state(planning_node.state());
    auto environment = kr::ps::ext::EvaluationEnvironment<Kind, kr::dl::semantics::FullEvaluationPolicy<Kind>>(*task_context, program);
    auto state_context = environment.make_dl_context(state);
    const auto feature = module_.query_features()[0];
    const auto query = std::visit([](auto concrete) { return concrete.feature(); }, feature.variant());
    {
        const auto rows = kr::ps::evaluate<Kind>(feature, state_context);
        ASSERT_EQ(rows.rows().size(), 1);
        EXPECT_TRUE(std::ranges::equal(kr::ps::evaluate<Kind>(feature, state_context).rows(), rows.rows()));
        const auto cached = environment.get_dl_caches().find_query(false, query).value();
        EXPECT_TRUE(std::ranges::equal(rows.rows(), cached.rows()));
        EXPECT_EQ(rows.columns().data(), cached.columns().data());
        EXPECT_TRUE(std::ranges::equal(rows.columns(), schema_of(query)));

        const auto successors = runir::datasets::labeled_successor_nodes(search, initial);
        ASSERT_FALSE(successors.empty());
        const auto stack = state.module_state();
        auto transition = environment.make_dl_transition_context(kr::ps::ext::planning_state(state),
                                                                 successors.front().node().state(),
                                                                 stack.arguments(),
                                                                 stack.registers(),
                                                                 stack.registers());
        {
            const auto target_rows = kr::ps::evaluate<Kind>(feature, transition.get_target_context());
            ASSERT_EQ(target_rows.rows().size(), 1);
            EXPECT_NE(urd::index<tyr::formalism::Object>(ygg::decode_value<ygg::uint_t>(target_rows.row(0).value(0))),
                      urd::index<tyr::formalism::Object>(ygg::decode_value<ygg::uint_t>(rows.row(0).value(0))));
            EXPECT_NE(&target_rows.context(), &rows.context());  // independent caches: other layers

            // The indexed program state supplies bindings; its prepared planning view may use builder storage.
            auto source_builder = runir::tests::heap_state_builder<Kind>();
            source_builder.assign(planning_node.state());
            auto target_builder = runir::tests::heap_state_builder<Kind>();
            target_builder.assign(successors.front().node().state());
            const auto prepared_source = urd::resolve(source_builder, *search.state_repository);
            const auto prepared_target = urd::resolve(target_builder, *search.state_repository);
            auto storage = kr::ps::ext::InternedExecutionStorage<Kind>(task_context, program);
            auto evaluators = kr::ps::ext::detail::RuleEvaluators<Kind, kr::dl::semantics::FullEvaluationPolicy<Kind>>(task_context, program);
            auto context = evaluators.make_context(storage, prepared_source);
            auto prepared_context = context.make_dl_context(state);
            static_assert(std::same_as<std::remove_cvref_t<decltype(prepared_context.get_state())>, tyr::planning::StateBuilderView<Kind>>);
            const auto prepared_rows = kr::ps::evaluate<Kind>(feature, prepared_context);
            ASSERT_EQ(prepared_rows.rows().size(), rows.rows().size());
            EXPECT_EQ(urd::index<tyr::formalism::Object>(ygg::decode_value<ygg::uint_t>(prepared_rows.row(0).value(0))),
                      urd::index<tyr::formalism::Object>(ygg::decode_value<ygg::uint_t>(rows.row(0).value(0))));
            const auto candidate = runir::datasets::LabeledPlanningNode<Kind, tyr::planning::StateBuilderView<Kind>> {
                successors.front().label(),
                runir::datasets::PlanningNode<Kind, tyr::planning::StateBuilderView<Kind>>(prepared_target,
                                                                                           successors.front().node().metric(),
                                                                                           successors.front().node().accumulators())
            };
            auto prepared_transition = context.make_dl_transition_context(state, candidate);
            const auto prepared_target_rows = kr::ps::evaluate<Kind>(feature, prepared_transition.get_target_context());
            ASSERT_EQ(prepared_target_rows.rows().size(), target_rows.rows().size());
            EXPECT_EQ(urd::index<tyr::formalism::Object>(ygg::decode_value<ygg::uint_t>(prepared_target_rows.row(0).value(0))),
                      urd::index<tyr::formalism::Object>(ygg::decode_value<ygg::uint_t>(target_rows.row(0).value(0))));
            EXPECT_EQ(urd::index<tyr::formalism::Object>(
                          ygg::decode_value<ygg::uint_t>(kr::ps::evaluate<Kind>(feature, prepared_transition.get_source_context()).row(0).value(0))),
                      urd::index<tyr::formalism::Object>(ygg::decode_value<ygg::uint_t>(rows.row(0).value(0))));
        }
        EXPECT_TRUE(environment.get_dl_target_caches().find_query(false, query).has_value());
        environment.reset_target();
        EXPECT_TRUE(environment.get_dl_caches().find_query(false, query).has_value());
        EXPECT_EQ(rows.rows().size(), 1);
        EXPECT_TRUE(std::ranges::equal(kr::ps::evaluate<Kind>(feature, state_context).rows(), rows.rows()));
    }
    environment.reset_source();
    EXPECT_TRUE(environment.get_dl_caches().get_queries(false).empty());
    const auto rebuilt = kr::ps::evaluate<Kind>(feature, state_context);
    EXPECT_EQ(rebuilt.rows().size(), 1);
    EXPECT_TRUE(std::ranges::equal(rebuilt.columns(), schema_of(query)));
}

template<tyr::TaskKind Kind>
void expect_binding_effects_and_empty_choices()
{
    const auto task_context =
        create_task_context<Kind>(benchmark_path("classical/tests/gripper/domain.pddl"), benchmark_path("classical/tests/gripper/test-1.pddl"));
    auto& repository = *task_context->domain_context->ext_repository;
    const auto domain = task_context->search_context->task->domain().domain();
    for (const auto role : { false, true })
        for (const auto choose : { false, true })
            for (const auto scenario : { 0, 1, 2, 3, 4 })
            {
                SCOPED_TRACE(fmt::format("role={}, choose={}, scenario={}", role, choose, scenario));
                const auto category = role ? "role" : "concept";
                const auto selected = role ? "(c_some (r_register r) (c_top))" : "(c_register r)";
                const auto candidates = scenario == 3 ? (role ? "(r_restriction (r_atomic_state \"at\") (c_bot))" : "(c_bot)") :
                                                        (role ? "(r_atomic_state \"at\")" : "(c_atomic_state \"ball\")");
                const auto effects =
                    scenario == 1 ? "(:effects (positive goal) (increases size) (unchanged total))" : (scenario == 2 ? "(:effects (decreases size))" : "");
                const auto source = fmt::format(R"(
(:module (:symbol binding) (:arguments) (:registers (:{0} r))
  (:entry source) (:memory source target)
  (:features
    (:{0} (:symbol candidates) (:expression {1}))
    (:boolean (:symbol goal) (:expression
      (b_nonempty (c_and {2} (c_some (r_atomic_goal "at" true) (c_top))))))
    (:numerical (:symbol size) (:expression (n_count {2})))
    (:numerical (:symbol total) (:expression (n_count (c_top)))))
  (:rules (:rule (:symbol bind) (:expression
    (:source-memory source) (:target-memory target)
    (:{3} (:conditions ({4} size) (negative goal))
      (:{0} candidates) (:register (:{0} r)) {5})))))
)",
                                                category,
                                                candidates,
                                                selected,
                                                choose ? "choose" : "load",
                                                scenario == 4 ? "greater_zero" : "equal_zero",
                                                effects);
                const auto module_ = kr::ps::ext::dl::parse_module(source, domain, repository);
                const auto program = create_program(repository, module_, { module_ });
                auto expander = kr::ps::ext::SuccessorExpander<Kind>(task_context, program);
                const auto planning_node = initial_planning_node(expander);
                const auto initial = expander.initial_state(planning_node.state());
                const auto steps = collect_steps(expander, initial);
                const auto successful = scenario < 2;
                if (successful)
                {
                    ASSERT_EQ(steps.size(), scenario == 0 ? 2 : 1);
                    for (const auto& step : steps)
                    {
                        EXPECT_EQ(step.status, kr::ps::ProgramOutcome::APPLIED);
                        const auto target = step.get_target();
                        EXPECT_EQ(target.state().index(), initial.state().index());
                        EXPECT_EQ(target.module_state().memory_state().name(), "target");
                        EXPECT_FALSE(step.planning_successor.has_value());
                        ASSERT_TRUE(step.rule);
                        const auto values = target.module_state().registers();
                        if (role)
                        {
                            ASSERT_TRUE(values.template values<kr::dl::RoleTag>()[0]);
                            const auto pair = values.template values<kr::dl::RoleTag>()[0].value();
                            EXPECT_EQ(pair.second.name(), "rooma");
                            if (scenario == 1)
                            {
                                EXPECT_EQ(pair.first.name(), "ball2");
                            }
                        }
                        else
                        {
                            ASSERT_TRUE(values.template values<kr::dl::ConceptTag>()[0]);
                            if (scenario == 1)
                            {
                                EXPECT_EQ(values.template values<kr::dl::ConceptTag>()[0].value().name(), "ball2");
                            }
                        }
                    }
                    const auto applied = expander.apply(initial, *steps.front().rule);
                    ASSERT_TRUE(applied);
                    EXPECT_EQ(applied->get_target().index(), steps.front().get_target().index());
                }
                else if (choose && scenario != 4)
                {
                    ASSERT_EQ(steps.size(), 1);
                    EXPECT_EQ(steps.front().status, kr::ps::ProgramOutcome::FAILURE);
                    EXPECT_EQ(steps.front().get_target().index(), initial.index());
                    ASSERT_TRUE(steps.front().rule);
                }
                else
                {
                    ASSERT_EQ(steps.size(), 1);
                    EXPECT_EQ(steps.front().status, kr::ps::ProgramOutcome::NO_APPLICABLE_ACTION);
                }
                for (const auto value : initial.module_state().registers().template values<kr::dl::ConceptTag>())
                    EXPECT_FALSE(value);
                for (const auto value : initial.module_state().registers().template values<kr::dl::RoleTag>())
                    EXPECT_FALSE(value);
                EXPECT_EQ(initial.module_state().memory_state().name(), "source");
                EXPECT_TRUE(collect_steps(expander, initial, false, [] { return true; }).empty());
            }
}

template<tyr::TaskKind Kind>
void expect_lazy_do_successors()
{
    for (const auto scenario : { 0, 1, 2, 3, 4, 5 })
    {
        SCOPED_TRACE(fmt::format("scenario={}", scenario));
        const auto task_context =
            create_task_context<Kind>(benchmark_path("classical/tests/gripper/domain.pddl"), benchmark_path("classical/tests/gripper/test-1.pddl"));
        auto& repository = *task_context->domain_context->ext_repository;
        auto& states = *task_context->search_context->state_repository;
        const auto domain = task_context->search_context->task->domain().domain();
        const auto selected_ball = scenario == 2 ? "(c_bot)" : scenario == 5 ? "(c_atomic_state \"room\")" : "(c_some (r_atomic_goal \"at\" true) (c_top))";
        const auto sketch = scenario == 4 ? R"(
    (:rule (:symbol move) (:expression
      (:source-memory source) (:target-memory sketch-target)
      (:sketch (:conditions) (:effects (unchanged Free)))))
)" :
                                            "";
        const auto source = fmt::format(R"(
(:module (:symbol lazy) (:arguments) (:registers)
  (:entry source) (:memory source do-target sketch-target)
  (:features
    (:concept (:symbol Ball) (:expression {0}))
    (:concept (:symbol Room) (:expression (c_atomic_state "room")))
    (:concept (:symbol Gripper) (:expression (c_atomic_state "gripper")))
    (:numerical (:symbol Free) (:expression (n_count (c_atomic_state "free")))))
  (:rules
    (:rule (:symbol pick) (:expression
      (:source-memory source) (:target-memory do-target)
      (:do (:conditions ({1} Free)) (:action "pick")
        (:arguments Ball Room Gripper) (:effects ({2} Free)))))
    {3}))
)",
                                        selected_ball,
                                        scenario == 3 ? "equal_zero" : "greater_zero",
                                        scenario == 1 ? "increases" : "decreases",
                                        sketch);
        const auto module_ = kr::ps::ext::dl::parse_module(source, domain, repository);
        const auto program = create_program(repository, module_, { module_ });
        auto expander = kr::ps::ext::SuccessorExpander<Kind>(task_context, program);
        const auto planning_node = initial_planning_node(expander);
        const auto initial = expander.initial_state(planning_node.state());
        ASSERT_EQ(states.template size<::tyr::planning::State<Kind>>(), 1);
        const auto count_bindings = [&]
        {
            size_t count = 0;
            for (const auto action : task_context->search_context->task->task().domain().actions())
                count += task_context->search_context->task->repository()->template size<ygg::Row<tyr::formalism::ActionVariant<tyr::LiftedTag>>>(action.index());
            return count;
        };
        const auto initial_binding_count = count_bindings();
        EXPECT_TRUE(collect_steps(expander, initial, false, [] { return true; }).empty());
        EXPECT_EQ(states.template size<::tyr::planning::State<Kind>>(), 1);

        const auto steps = collect_steps(expander, initial);
        if constexpr (std::same_as<Kind, tyr::LiftedTag>)
            EXPECT_EQ(count_bindings(), initial_binding_count + (scenario == 0 ? 2 : scenario == 4 ? 4 : 0));
        else
            EXPECT_EQ(count_bindings(), initial_binding_count);
        if (scenario < 2)
        {
            // Only ball2's two pick bindings construct states. Other balls and
            // the unrelated move schema must not be expanded before filtering.
            EXPECT_EQ(states.template size<::tyr::planning::State<Kind>>(), 3);
        }
        else if (scenario < 4 || scenario == 5)
        {
            // A nonempty argument denotation can still reject every candidate.
            EXPECT_EQ(states.template size<::tyr::planning::State<Kind>>(), 1);
        }
        if (scenario == 0 || scenario == 4)
        {
            ASSERT_EQ(steps.size(), scenario == 4 ? 4 : 2);
            auto moves = static_cast<std::size_t>(0);
            for (const auto& step : steps)
            {
                EXPECT_EQ(step.status, kr::ps::ProgramOutcome::APPLIED);
                ASSERT_TRUE(step.planning_successor.has_value());
                const auto action = runir::datasets::label_binding(step.planning_successor->label());
                if (action.relation().name() == "pick")
                {
                    EXPECT_EQ(action.template resolve<tyr::formalism::Object>()[0].name(), "ball2");
                    EXPECT_EQ(step.get_target().module_state().memory_state().name(), "do-target");
                }
                else
                {
                    EXPECT_EQ(action.relation().name(), "move");
                    EXPECT_EQ(step.get_target().module_state().memory_state().name(), "sketch-target");
                    ++moves;
                }
            }
            EXPECT_EQ(moves, scenario == 4 ? 2 : 0);
        }
        else
        {
            ASSERT_EQ(steps.size(), 1);
            EXPECT_EQ(steps.front().status, kr::ps::ProgramOutcome::NO_APPLICABLE_ACTION);
        }

        const auto same_step = [](const auto& left, const auto& right)
        {
            return left.status == right.status && left.get_target().index() == right.get_target().index() && left.rule.has_value() == right.rule.has_value()
                   && (!left.rule || left.rule->index() == right.rule->index()) && left.planning_successor.has_value() == right.planning_successor.has_value()
                   && (!left.planning_successor.has_value() || left.planning_successor->label() == right.planning_successor->label());
        };
        const auto repeated = collect_steps(expander, initial);
        EXPECT_TRUE(std::ranges::equal(steps, repeated, same_step));
        EXPECT_TRUE(collect_steps(expander, initial, false, [] { return true; }).empty());
        if (scenario == 0)
        {
            ASSERT_TRUE(steps.front().rule);
            EXPECT_FALSE(expander.apply(initial, *steps.front().rule));
        }
    }
}

template<tyr::TaskKind Kind>
void expect_control_only_steps_do_not_generate_planning_successors()
{
    const auto task_context =
        create_task_context<Kind>(benchmark_path("classical/tests/gripper/domain.pddl"), benchmark_path("classical/tests/gripper/test-1.pddl"));
    auto& repository = *task_context->domain_context->ext_repository;
    auto& states = *task_context->search_context->state_repository;
    const auto program = kr::ps::ext::dl::parse_program(R"(
(:program (:entry root)
  (:module (:symbol root) (:arguments) (:registers (:concept r))
    (:entry source) (:memory source loaded chosen called skipped)
    (:features
      (:concept (:symbol Ball) (:expression (c_some (r_atomic_goal "at" true) (c_top)))))
    (:rules
      (:rule (:symbol load) (:expression
        (:source-memory source) (:target-memory loaded)
        (:load (:conditions) (:concept Ball) (:register (:concept r)))))
      (:rule (:symbol choose) (:expression
        (:source-memory source) (:target-memory chosen)
        (:choose (:conditions) (:concept Ball) (:register (:concept r)))))
      (:rule (:symbol call) (:expression
        (:source-memory source) (:target-memory called)
        (:call (:conditions) (:callee leaf) (:arguments))))
      (:rule (:symbol skip) (:expression
        (:source-memory source) (:target-memory skipped)
        (:sketch (:conditions) (:effects))))))
  (:module (:symbol leaf) (:arguments) (:registers)
    (:entry source) (:memory source) (:features) (:rules)))
)",
                                                        task_context->search_context->task->domain().domain(),
                                                        repository);
    auto expander = kr::ps::ext::SuccessorExpander<Kind>(task_context, program);
    const auto planning_node = initial_planning_node(expander);
    const auto initial = expander.initial_state(planning_node.state());
    ASSERT_EQ(states.template size<::tyr::planning::State<Kind>>(), 1);
    const auto steps = collect_steps(expander, initial);
    ASSERT_EQ(steps.size(), 4);
    for (const auto& step : steps)
    {
        EXPECT_EQ(step.status, kr::ps::ProgramOutcome::APPLIED);
        EXPECT_EQ(step.get_target().state().index(), initial.state().index());
        EXPECT_FALSE(step.planning_successor.has_value());
        ASSERT_TRUE(step.rule);
        const auto applied = expander.apply(initial, step.rule.value());
        ASSERT_TRUE(applied);
        EXPECT_EQ(applied.value().get_target().index(), step.get_target().index());
        if (step.get_target().module_state().memory_state().name() == "skipped")
        {
            EXPECT_FALSE(expander.apply(step.get_target(), step.rule.value()));
        }
    }
    EXPECT_EQ(states.template size<::tyr::planning::State<Kind>>(), 1);
    for (const auto universal : { false, true })
    {
        auto options = kr::ps::ext::ProgramSearchOptions<Kind> {};
        options.universal = universal;
        EXPECT_EQ(kr::ps::ext::find_solution(task_context, program, options).status, kr::ps::ProofStatus::FAILURE);
        EXPECT_EQ(states.template size<::tyr::planning::State<Kind>>(), 1);
    }
    auto& search = *task_context->search_context;
    const auto successors = runir::datasets::labeled_successor_nodes(search, planning_node);
    ASSERT_FALSE(successors.empty());
    EXPECT_FALSE(expander.matching_rule(initial, successors.front()));
}

template<tyr::TaskKind Kind>
void expect_transient_program_states_retain_values_and_intern_callers()
{
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/ps/ext/choose";
    const auto context = create_task_context<Kind>(directory / "domain.pddl", directory / "task.pddl");
    auto& repository = *context->domain_context->ext_repository;
    auto& search = *context->search_context;
    auto& controls = *context->control_repository;
    const auto entry = create_memory_state(repository, "entry");
    const auto outer_return = create_memory_state(repository, "outer-return");
    const auto inner_return = create_memory_state(repository, "inner-return");
    const auto module_ = create_module(repository, "module", entry, { entry, outer_return, inner_return });
    const auto program = create_program(repository, module_, { module_ });
    auto storage = kr::ps::ext::TransientExecutionStorage<Kind>(context, program);
    const auto initial_node = runir::datasets::initial_node(search);
    const auto initial = storage.initial_state(initial_node.state());
    EXPECT_FALSE(storage.view(initial).call_stack());
    EXPECT_EQ(controls.template size<kr::ps::ext::CallStack>(), 0);
    // A transient storage's state holds its planning state and its activation built.
    const auto source = urd::built_view(storage.view(initial).state());
    const auto bindings = runir::datasets::applicable_action_bindings(search, initial_node);
    ASSERT_EQ(bindings.size(), 2);

    const auto outer_caller = storage.save_caller(storage.view(initial), outer_return);
    EXPECT_EQ(storage.save_caller(storage.view(initial), outer_return).index(), outer_caller.index());
    EXPECT_EQ(controls.template size<kr::ps::ext::CallStack>(), 1);
    const auto initial_module = urd::built_view(storage.view(initial).module_state());
    const auto callee = storage.store(source, module_, entry, initial_module.registers(), initial_module.arguments(), std::optional(outer_caller));
    const auto inner_caller = storage.save_caller(storage.view(callee), inner_return);
    EXPECT_EQ(storage.save_caller(storage.view(callee), inner_return).index(), inner_caller.index());
    EXPECT_EQ(controls.template size<kr::ps::ext::CallStack>(), 2);
    ASSERT_TRUE(inner_caller.caller());
    EXPECT_EQ(inner_caller.caller().value().index(), outer_caller.index());
    EXPECT_FALSE(outer_caller.caller());

    const auto source_node = runir::datasets::node_of<Kind>(source);
    const auto first = storage.successor(runir::datasets::actions_for<Kind>(search, source_node, bindings.front()), bindings.front());
    const auto* scratch = &first.state().numeric_storage().values();
    auto expected = runir::tests::heap_state_builder<Kind>();
    expected.assign(first.state());
    const auto retained = storage.store(first.state(), module_, entry, initial_module.registers(), initial_module.arguments(), std::optional(inner_caller));
    const auto& retained_call_stack = retained->call_stack;
    ASSERT_TRUE(retained_call_stack.has_value());
    EXPECT_EQ(retained_call_stack.has_value() ? std::get<0>(*retained_call_stack) : urd::index<kr::ps::ext::CallStack>(), inner_caller.index());

    // Generating another candidate overwrites scratch, but not the accepted program state.
    const auto second = storage.successor(runir::datasets::actions_for<Kind>(search, source_node, bindings.back()), bindings.back());
    EXPECT_EQ(&second.state().numeric_storage().values(), scratch);
    auto second_values = runir::tests::heap_state_builder<Kind>();
    second_values.assign(second.state());
    auto initial_values = runir::tests::heap_state_builder<Kind>();
    initial_values.assign(initial_node.state());
    EXPECT_TRUE(urd::EqualTo<StateBuilder<Kind>> {}(built_state(*retained), expected));
    EXPECT_FALSE(urd::EqualTo<StateBuilder<Kind>> {}(built_state(*retained), second_values));
    EXPECT_TRUE(urd::EqualTo<StateBuilder<Kind>> {}(built_state(*initial), initial_values));

    const auto copy = storage.retain(storage.view(retained));
    const auto& copy_call_stack = copy->call_stack;
    ASSERT_TRUE(copy_call_stack.has_value());
    EXPECT_EQ(copy_call_stack.has_value() ? std::get<0>(*copy_call_stack) : urd::index<kr::ps::ext::CallStack>(), inner_caller.index());
    const auto caller = storage.view(copy).call_stack();
    ASSERT_TRUE(caller);
    const auto frame = urd::interned_view(caller.value());  // a frame is interned
    EXPECT_EQ(frame.index(), inner_caller.index());
    // Return: the frame's activation and caller over the current planning state.
    const auto returned = storage.store(kr::ps::ext::planning_state(storage.view(copy)), frame.module_state(), frame.caller());
    const auto& returned_call_stack = returned->call_stack;
    ASSERT_TRUE(returned_call_stack.has_value());
    EXPECT_EQ(returned_call_stack.has_value() ? std::get<0>(*returned_call_stack) : urd::index<kr::ps::ext::CallStack>(), outer_caller.index());
    EXPECT_TRUE(urd::EqualTo<kr::ps::ext::MemoryStateView> {}(memory_state_of(storage.view(returned)), inner_return));

    const auto materialized = storage.materialize(storage.view(retained));
    const auto materialized_inner = materialized.call_stack();
    ASSERT_TRUE(materialized_inner);
    EXPECT_EQ(materialized_inner.value().index(), inner_caller.index());
    EXPECT_TRUE(urd::EqualTo<kr::ps::ext::MemoryStateView> {}(materialized_inner.value().module_state().memory_state(), inner_return));
    const auto materialized_outer = materialized_inner.value().caller();
    ASSERT_TRUE(materialized_outer);
    EXPECT_EQ(materialized_outer.value().index(), outer_caller.index());
    EXPECT_TRUE(urd::EqualTo<kr::ps::ext::MemoryStateView> {}(materialized_outer.value().module_state().memory_state(), outer_return));
    EXPECT_FALSE(materialized_outer.value().caller());
    EXPECT_EQ(controls.template size<kr::ps::ext::CallStack>(), 2);

    // Reusing a released slot must replace its values without replacing its buffers.
    auto planning_values = urd::clone(expected);
    urd::built(planning_values.numeric_storage).values = { 3.0 };
    const auto planning = urd::resolve(planning_values, *search.state_repository);
    auto register_values = urd::data<kr::dl::semantics::RegisterValues>();
    register_values.concept_values.emplace_back(urd::index<tyr::formalism::Object>(0));
    register_values.role_values.emplace_back(::cista::pair { urd::index<tyr::formalism::Object>(0), urd::index<tyr::formalism::Object>(1) });
    const auto registers = storage.registers(register_values);
    auto recycled = storage.store(planning, module_, inner_return, registers, initial_module.arguments(), std::optional(inner_caller));
    const auto* slot = recycled.get();
    const auto numeric_buffer = std::ranges::data(urd::built(built_state(*recycled).numeric_storage).values);
    const auto numeric_capacity = urd::built(built_state(*recycled).numeric_storage).values.capacity();
    const auto concept_buffer = built_registers(*recycled).concept_values.data();
    const auto concept_capacity = built_registers(*recycled).concept_values.capacity();
    const auto role_buffer = built_registers(*recycled).role_values.data();
    const auto role_capacity = built_registers(*recycled).role_values.capacity();
    recycled = {};
    planning_values.assign(initial_node.state());
    urd::built(planning_values.numeric_storage).values = { 4.0 };
    register_values.concept_values.front() = urd::index<tyr::formalism::Object>(1);
    register_values.role_values.front().value().first = urd::index<tyr::formalism::Object>(1);
    register_values.role_values.front().value().second = urd::index<tyr::formalism::Object>(0);
    const auto reused = storage.store(planning, module_, entry, registers, initial_module.arguments(), std::optional<kr::ps::ext::CallStackView>());
    EXPECT_EQ(reused.get(), slot);
    EXPECT_EQ(std::ranges::data(urd::built(built_state(*reused).numeric_storage).values), numeric_buffer);
    EXPECT_EQ(urd::built(built_state(*reused).numeric_storage).values.capacity(), numeric_capacity);
    EXPECT_EQ(built_registers(*reused).concept_values.data(), concept_buffer);
    EXPECT_EQ(built_registers(*reused).concept_values.capacity(), concept_capacity);
    EXPECT_EQ(built_registers(*reused).role_values.data(), role_buffer);
    EXPECT_EQ(built_registers(*reused).role_values.capacity(), role_capacity);
    EXPECT_EQ(urd::built(built_state(*reused).numeric_storage).values.front(), 4.0);
    auto reused_registers = urd::data<kr::dl::semantics::RegisterValues>();
    urd::visit_view(storage.view(reused).module_state(),
                    [&](const auto& activation)
                    { urd::visit_view(activation.registers(), [&](const auto& values) { kr::dl::semantics::assign(reused_registers, values); }); });
    EXPECT_TRUE(urd::EqualTo<urd::data<kr::dl::semantics::RegisterValues>> {}(reused_registers, register_values));
    EXPECT_FALSE(storage.view(reused).call_stack());
    EXPECT_EQ(memory_state_of(storage.view(reused)).index(), entry.index());
    EXPECT_TRUE(urd::EqualTo<StateBuilder<Kind>> {}(built_state(*reused), planning_values));
    EXPECT_TRUE(urd::EqualTo<StateBuilder<Kind>> {}(built_state(*retained), expected));
}

template<tyr::TaskKind Kind, kr::ps::ext::RuleKind Tag>
void expect_unknown_action_rejected_during_preparation()
{
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/ps/ext/choose";
    const auto task_context = create_task_context<Kind>(directory / "domain.pddl", directory / "task.pddl");
    auto& repository = *task_context->domain_context->ext_repository;
    const auto parsed = kr::ps::ext::dl::parse_module(R"(
(:module (:symbol actions) (:arguments) (:registers)
  (:entry source) (:memory source unreachable)
  (:features (:query (:symbol Moves) (:expression (q_atomic_state "edge" (from to)))))
  (:rules))
)",
                                                      task_context->search_context->task->domain().domain(),
                                                      repository);
    // Programmatic rules can bypass the parser's schema lookup. Even an
    // unreachable rule must have its action resolved when preparing the program.
    auto action_data = urd::data<kr::ps::ext::Rule<Tag>> {};
    action_data.source = create_memory_state(repository, "unreachable").index();
    action_data.target = parsed.entry_memory_state().index();
    action_data.action_name = "missing-action";
    if constexpr (std::same_as<Tag, kr::ps::ext::ActionTag>)
        action_data.query_feature = parsed.query_features()[0].index();
    const auto action_rule = repository.insert(action_data).first;
    auto variant_data = urd::data<kr::ps::Rule<kr::ExtFamilyTag>>(std::string("missing-schema"), action_rule.index());
    const auto variant = repository.insert(variant_data).first;
    auto module_data = runir::tests::copy_fields(*parsed.context()[parsed.index()]);
    auto transition = urd::flat_vector<urd::index<kr::ps::Rule<kr::ExtFamilyTag>>> {};
    transition.push_back(variant.index());
    module_data.memory_transitions.push_back(std::move(transition));
    kr::ps::ext::canonicalize(module_data);
    const auto module_ = repository.insert(module_data).first;
    const auto program = create_program(repository, module_, { module_ });
    const auto num_states = task_context->search_context->state_repository->template size<::tyr::planning::State<Kind>>();
    try
    {
        auto expander = kr::ps::ext::SuccessorExpander<Kind>(task_context, program);
        FAIL() << "Preparing an unknown action schema must fail before state evaluation";
    }
    catch (const std::logic_error& error)
    {
        if constexpr (std::same_as<Tag, kr::ps::ext::ActionTag>)
            EXPECT_EQ(std::string(error.what()), "Action rule: action schema does not exist in the domain.");
        else
            EXPECT_EQ(std::string(error.what()), "Do rule: action schema does not exist in the domain.");
    }
    EXPECT_EQ(task_context->search_context->state_repository->template size<::tyr::planning::State<Kind>>(), num_states);
}

template<tyr::TaskKind Kind>
void expect_query_action_contracts()
{
    const auto valid_query = std::string(R"((q_join (q_atomic_state "edge" (from to)) (q_atomic_state "at" (from))))");
    for (const auto scenario : { 0, 1, 2, 3, 4 })
    {
        SCOPED_TRACE(fmt::format("query action scenario={}", scenario));
        const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/ps/ext/choose";
        const auto task_context = create_task_context<Kind>(directory / "domain.pddl", directory / "task.pddl");
        auto& repository = *task_context->domain_context->ext_repository;
        const auto query = scenario == 1 ? fmt::format("(q_difference {} {})", valid_query, valid_query) :
                           scenario == 3 ? fmt::format(R"((q_union {} (q_atomic_state "edge" (from to))))", valid_query) :
                           scenario == 4 ? fmt::format("(q_project (to from) {})", valid_query) :
                                           valid_query;
        const auto source = fmt::format(R"(
(:module (:symbol actions) (:arguments) (:registers)
  (:entry source) (:memory source target)
  (:features
    (:query (:symbol Moves) (:expression {0}))
    (:numerical (:symbol N) (:expression (n_count (c_atomic_state "at")))))
  (:rules (:rule (:symbol move) (:expression
    (:source-memory source) (:target-memory target)
    (:action (:conditions) (:action "move") (:query Moves) (:effects ({1} N)))))))
)",
                                        query,
                                        scenario == 2 ? "decreases" : "unchanged");
        const auto module_ = kr::ps::ext::dl::parse_module(source, task_context->search_context->task->domain().domain(), repository);
        const auto program = create_program(repository, module_, { module_ });
        auto expander = kr::ps::ext::SuccessorExpander<Kind>(task_context, program);
        const auto planning_node = initial_planning_node(expander);
        const auto initial = expander.initial_state(planning_node.state());
        const auto rule = module_.memory_transitions()[0][0];
        auto lazy = urd::Store<urd::sequence<kr::ps::ProgramStep<kr::ExtFamilyTag, Kind>>> {};
        if (scenario == 2)
        {
            // Effects filter Action transitions: no move decreases N, so none is offered or matched.
            for (const auto first_only : { false, true })
            {
                const auto steps = collect_steps(expander, initial, first_only);
                ASSERT_EQ(steps.size(), 1);
                EXPECT_EQ(steps.front().status, kr::ps::ProgramOutcome::NO_APPLICABLE_ACTION);
            }
            auto& search = *task_context->search_context;
            const auto successors = runir::datasets::labeled_successor_nodes(search, planning_node);
            ASSERT_FALSE(successors.empty());
            EXPECT_FALSE(expander.matching_rule(initial, successors.front()).has_value());
            continue;
        }
        if (scenario == 4)
        {
            EXPECT_THROW(collect_steps(expander, initial), std::logic_error);
            EXPECT_THROW(lazy = collect_steps(expander, initial, true), std::logic_error);
            continue;
        }
        if (scenario == 3)
        {
            // A query's rows are in value order: an inapplicable edge row comes before the applicable ones, so greedy
            // execution reaches it too; a contract violation either way.
            EXPECT_THROW(lazy = collect_steps(expander, initial, true), std::logic_error);
            auto options = kr::ps::ext::ProgramSearchOptions<Kind> {};
            EXPECT_THROW(kr::ps::ext::find_solution(task_context, program, options), std::logic_error);
            options.universal = true;
            EXPECT_THROW(kr::ps::ext::find_solution(task_context, program, options), std::logic_error);
            EXPECT_THROW(collect_steps(expander, initial), std::logic_error);
            continue;
        }
        if (scenario == 0)
        {
            auto storage = kr::ps::ext::InternedExecutionStorage<Kind>(task_context, program);
            auto evaluators = kr::ps::ext::detail::RuleEvaluators<Kind>(task_context, program);
            auto context = evaluators.make_context(storage, planning_node.state());
            auto& generator = *task_context->search_context->successor_generator;
            std::visit(
                [&]<kr::ps::ext::RuleKind Tag>(kr::ps::ext::RuleView<Tag> concrete)
                {
                    if constexpr (std::same_as<Tag, kr::ps::ext::ActionTag>)
                        for (const auto action : task_context->search_context->task->task().domain().actions())
                            if (action.name().str() == concrete.action_name())
                            {
                                const auto evaluator = kr::ps::ext::detail::ActionRuleEvaluator<Kind>(concrete, rule, action);
                                const auto count =
                                    task_context->search_context->task->repository()->template size<ygg::Row<tyr::formalism::ActionVariant<tyr::LiftedTag>>>(
                                        action.index());
                                auto matched = static_cast<size_t>(0);
                                const auto source_node = runir::datasets::node_of<Kind>(planning_node.state());
                                auto filter = tyr::planning::ActionBindingFilter<Kind> {};
                                filter.action = action;
                                const auto actions = generator.applicable_actions(source_node, filter);
                                EXPECT_TRUE(generator.for_each_applicable_action_binding(
                                    actions,
                                    [&](tyr::planning::ActionBindingView<Kind> binding)
                                    {
                                        const auto target = storage.successor(actions, binding);
                                        EXPECT_TRUE(evaluator.matches(
                                            context,
                                            initial,
                                            actions,
                                            runir::datasets::LabeledPlanningNode<Kind,
                                                                                 tyr::planning::SharedStateBuilderView<Kind>,
                                                                                 tyr::planning::ActionBindingView<Kind>> { binding, target }));
                                        ++matched;
                                        return true;
                                    }));
                                EXPECT_EQ(matched, 2);
                                EXPECT_EQ(task_context->search_context->task->repository()->template size<ygg::Row<tyr::formalism::ActionVariant<tyr::LiftedTag>>>(
                                              action.index()),
                                          count);
                            }
                },
                rule.variant());
        }
        const auto steps = collect_steps(expander, initial);
        if (scenario == 1)
        {
            ASSERT_EQ(steps.size(), 1);
            EXPECT_EQ(steps.front().status, kr::ps::ProgramOutcome::NO_APPLICABLE_ACTION);
            EXPECT_EQ(task_context->search_context->state_repository->template size<::tyr::planning::State<Kind>>(), 1);
            continue;
        }
        ASSERT_EQ(steps.size(), 2);
        for (const auto& step : steps)
        {
            ASSERT_TRUE(step.planning_successor.has_value());
            const auto candidate = runir::datasets::unpacked(step.planning_successor.value());
            EXPECT_EQ(candidate.label().template resolve<tyr::formalism::Object>()[0].name(), "start");
            EXPECT_EQ(step.get_target().module_state().memory_state().name(), "target");
            const auto matching = expander.matching_rule(initial, candidate);
            ASSERT_TRUE(matching);
            EXPECT_EQ(matching.value().index(), rule.index());
            const auto applied = expander.apply(initial, rule, candidate);
            ASSERT_TRUE(applied);
            EXPECT_EQ(applied.value().get_target().index(), step.get_target().index());
        }
        EXPECT_FALSE(expander.apply(initial, rule));
    }
}

template<tyr::TaskKind Kind>
void expect_callback_selection_stops_after_selected_rule()
{
    for (const auto choose : { false, true })
    {
        const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/ps/ext/choose";
        const auto task_context = create_task_context<Kind>(directory / "domain.pddl", directory / "task.pddl");
        auto& repository = *task_context->domain_context->ext_repository;
        const auto source = fmt::format(R"(
(:module (:symbol selection) (:arguments) (:registers (:concept r))
  (:entry source) (:memory source selected invalid)
  (:features
    (:concept (:symbol Candidates) (:expression (c_atomic_state "candidate")))
    (:query (:symbol Invalid) (:expression (q_atomic_state "edge" (from to)))))
  (:rules
    (:rule (:symbol first) (:expression (:source-memory source) (:target-memory selected)
      (:{0} (:conditions) (:concept Candidates) (:register (:concept r)))))
    (:rule (:symbol later) (:expression (:source-memory source) (:target-memory invalid)
      (:action (:conditions) (:action "move") (:query Invalid) (:effects))))))
)",
                                        choose ? "choose" : "load");
        const auto module_ = kr::ps::ext::dl::parse_module(source, task_context->search_context->task->domain().domain(), repository);
        const auto program = create_program(repository, module_, { module_ });
        auto expander = kr::ps::ext::SuccessorExpander<Kind>(task_context, program);
        const auto planning_node = initial_planning_node(expander);
        const auto initial = expander.initial_state(planning_node.state());
        const auto steps = collect_steps(expander, initial, true);
        ASSERT_EQ(steps.size(), choose ? 2 : 1);
        for (const auto& step : steps)
            EXPECT_EQ(step.get_target().module_state().memory_state().name(), "selected");
        EXPECT_EQ(task_context->search_context->state_repository->template size<::tyr::planning::State<Kind>>(), 1);
        EXPECT_THROW(collect_steps(expander, initial), std::logic_error);
    }
}

template<tyr::TaskKind Kind>
void expect_rule_occurrence_order()
{
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/ps/ext/choose";
    const auto task_context = create_task_context<Kind>(directory / "domain.pddl", directory / "task.pddl");
    auto& repository = *task_context->domain_context->ext_repository;
    const auto domain = task_context->search_context->task->domain().domain();
    const auto parsed = kr::ps::ext::dl::parse_module(R"(
(:module (:symbol ordered) (:arguments) (:registers)
  (:entry source) (:memory source other first second)
  (:features)
  (:rules
    (:rule (:symbol first) (:expression (:source-memory source) (:target-memory first)
      (:sketch (:conditions) (:effects))))
    (:rule (:symbol second) (:expression (:source-memory source) (:target-memory second)
      (:sketch (:conditions) (:effects))))
    (:rule (:symbol inactive) (:expression (:source-memory other) (:target-memory first)
      (:sketch (:conditions) (:effects))))))
)",
                                                      domain,
                                                      repository);
    auto data = runir::tests::copy_fields(*parsed.context()[parsed.index()]);
    data.memory_transitions.clear();
    // Occurrences, including repetitions, retain module order rather than rule-index order.
    for (const auto row : { 1, 2, 0, 1 })
        data.memory_transitions.push_back(parsed.context()[parsed.index()]->memory_transitions[row]);
    const auto module_ = repository.insert(data).first;
    const auto other = kr::ps::ext::dl::parse_module(R"(
(:module (:symbol other) (:arguments) (:registers)
  (:entry source) (:memory source outside)
  (:features)
  (:rules (:rule (:symbol outside) (:expression (:source-memory source) (:target-memory outside)
    (:sketch (:conditions) (:effects))))))
)",
                                                     domain,
                                                     repository);
    const auto program = create_program(repository, module_, { module_, other, module_ });
    auto expander = kr::ps::ext::SuccessorExpander<Kind>(task_context, program);
    const auto planning_node = initial_planning_node(expander);
    const auto initial = expander.initial_state(planning_node.state());
    const auto steps = collect_steps(expander, initial);
    ASSERT_EQ(steps.size(), 3);
    const auto expected = std::array { parsed.memory_transitions()[1][0], parsed.memory_transitions()[0][0], parsed.memory_transitions()[1][0] };
    for (size_t i = 0; i < steps.size(); ++i)
    {
        ASSERT_TRUE(steps[i].rule);
        EXPECT_EQ(steps[i].rule.value(), expected[i]);
    }
}

template<tyr::TaskKind Kind>
void expect_callback_sketch_order_and_cancellation()
{
    const auto source = std::string(R"(
(:module (:symbol order) (:arguments) (:registers)
  (:entry source) (:memory source impossible picked)
  (:features
    (:concept (:symbol Ball) (:expression (c_atomic_state "ball")))
    (:concept (:symbol Room) (:expression (c_atomic_state "room")))
    (:concept (:symbol Gripper) (:expression (c_atomic_state "gripper")))
    (:numerical (:symbol Free) (:expression (n_count (c_atomic_state "free")))))
  (:rules
    (:rule (:symbol next) (:expression (:source-memory source) (:target-memory picked)
      (:sketch (:conditions) (:effects (decreases Free)))))
    (:rule (:symbol rejected) (:expression (:source-memory source) (:target-memory impossible)
      (:do (:conditions) (:action "pick") (:arguments Ball Room Gripper) (:effects (increases Free)))))))
)");
    // Sketch rules with effects are expanded after all other rules, so the rejecting Do rule runs first despite its position.
    for (const auto cancelled : { true, false })
    {
        const auto task_context =
            create_task_context<Kind>(benchmark_path("classical/tests/gripper/domain.pddl"), benchmark_path("classical/tests/gripper/test-1.pddl"));
        auto& repository = *task_context->domain_context->ext_repository;
        auto& states = *task_context->search_context->state_repository;
        const auto module_ = kr::ps::ext::dl::parse_module(source, task_context->search_context->task->domain().domain(), repository);
        const auto program = create_program(repository, module_, { module_ });
        auto expander = kr::ps::ext::SuccessorExpander<Kind>(task_context, program);
        const auto planning_node = initial_planning_node(expander);
        const auto initial = expander.initial_state(planning_node.state());
        const auto count_bindings = [&]
        {
            size_t count = 0;
            for (const auto action : task_context->search_context->task->task().domain().actions())
                count += task_context->search_context->task->repository()->template size<ygg::Row<tyr::formalism::ActionVariant<tyr::LiftedTag>>>(action.index());
            return count;
        };
        const auto initial_binding_count = count_bindings();
        using Step = kr::ps::ProgramStep<kr::ExtFamilyTag, Kind>;
        auto selected = urd::Store<urd::sequence<Step>> {};
        auto statistics = kr::ps::ext::ProgramSearchStatistics {};
        const auto emit = [&](const auto& expansion)
        {
            EXPECT_GT(statistics.num_generated, 0);
            if constexpr (std::same_as<std::remove_cvref_t<decltype(expansion)>, Step>)
                selected.push_back(expansion);
            else
                ADD_FAILURE() << "Expected a program step";
            return false;
        };
        EXPECT_FALSE(expander.for_each_successor(initial, statistics, emit, [] { return true; }));
        EXPECT_TRUE(selected.empty());
        EXPECT_EQ(statistics.num_generated, 0);
        EXPECT_EQ(states.template size<::tyr::planning::State<Kind>>(), 1);
        EXPECT_EQ(count_bindings(), initial_binding_count);
        const auto stop = [&] { return cancelled && states.template size<::tyr::planning::State<Kind>>() > 1; };
        EXPECT_FALSE(expander.for_each_successor(initial, statistics, emit, stop));
        if (cancelled)
        {
            EXPECT_TRUE(selected.empty());
            EXPECT_EQ(states.template size<::tyr::planning::State<Kind>>(), 2);
            EXPECT_EQ(count_bindings(), initial_binding_count);
            continue;
        }
        ASSERT_EQ(selected.size(), 1);
        EXPECT_EQ(count_bindings(), initial_binding_count + (std::same_as<Kind, tyr::LiftedTag> ? 1 : 0));
        auto complete = urd::Store<urd::sequence<Step>> {};
        EXPECT_TRUE(expander.for_each_successor(
            initial,
            statistics,
            [&](const auto& expansion)
            {
                if constexpr (std::same_as<std::remove_cvref_t<decltype(expansion)>, Step>)
                    complete.push_back(expansion);
                else
                    ADD_FAILURE() << "Expected a program step";
                return true;
            },
            [] { return false; }));
        ASSERT_GT(complete.size(), 1);
        EXPECT_EQ(selected.front().get_target().index(), complete.front().get_target().index());
        EXPECT_EQ(selected.front().planning_successor.value().label(), complete.front().planning_successor.value().label());
        EXPECT_EQ(statistics.num_expanded, 0);
    }
}

template<tyr::TaskKind Kind>
void expect_query_action_existential_binding()
{
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/ps/ext/action_existential";
    const auto task_context = create_task_context<Kind>(directory / "domain.pddl", directory / "task.pddl");
    auto& repository = *task_context->domain_context->ext_repository;
    const auto domain = task_context->search_context->task->domain().domain();
    ASSERT_EQ(domain.actions().size(), 1);
    const auto action = domain.actions()[0];
    ASSERT_EQ(action.arity(), 2);
    const auto module_ = kr::ps::ext::dl::parse_module(R"(
(:module (:symbol witness) (:arguments) (:registers)
  (:entry source) (:memory source target)
  (:features (:query (:symbol Bindings) (:expression (q_atomic_state "supports" (x witness)))))
  (:rules (:rule (:symbol finish) (:expression
    (:source-memory source) (:target-memory target)
    (:action (:conditions) (:action "finish") (:query Bindings) (:effects))))))
)",
                                                       domain,
                                                       repository);
    const auto program = create_program(repository, module_, { module_ });
    auto expander = kr::ps::ext::SuccessorExpander<Kind>(task_context, program);
    const auto planning_node = initial_planning_node(expander);
    const auto steps = collect_steps(expander, expander.initial_state(planning_node.state()));
    ASSERT_EQ(steps.size(), 1);
    ASSERT_TRUE(steps.front().planning_successor.has_value());
    const auto objects = runir::datasets::label_binding(steps.front().planning_successor.value().label()).template resolve<tyr::formalism::Object>();
    ASSERT_EQ(objects.size(), 2);
    EXPECT_EQ(objects[0].name(), "start");
    EXPECT_EQ(objects[1].name(), "proof");
    EXPECT_TRUE(is_planning_goal(expander, kr::ps::ext::planning_state(steps.front().get_target())));
    EXPECT_TRUE(kr::ps::ext::find_solution(task_context, program, kr::ps::ext::ProgramSearchOptions<Kind> {}).is_successful());
}

template<tyr::TaskKind Kind>
void expect_query_action_nullary_binding()
{
    for (const auto empty : { false, true })
    {
        const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/ps/ext/action_nullary";
        const auto task_context = create_task_context<Kind>(directory / "domain.pddl", directory / "task.pddl");
        auto& repository = *task_context->domain_context->ext_repository;
        const auto truth = std::string(R"((q_atomic_state "truth" ()))");
        const auto query = empty ? fmt::format("(q_difference {} {})", truth, truth) : truth;
        const auto source = fmt::format(R"(
(:module (:symbol nullary) (:arguments) (:registers)
  (:entry source) (:memory source)
  (:features (:query (:symbol Bindings) (:expression {0})))
  (:rules (:rule (:symbol finish) (:expression
    (:source-memory source) (:target-memory source)
    (:action (:conditions) (:action "finish") (:query Bindings) (:effects))))))
)",
                                        query);
        const auto module_ = kr::ps::ext::dl::parse_module(source, task_context->search_context->task->domain().domain(), repository);
        const auto program = create_program(repository, module_, { module_ });
        auto expander = kr::ps::ext::SuccessorExpander<Kind>(task_context, program);
        const auto planning_node = initial_planning_node(expander);
        const auto initial = expander.initial_state(planning_node.state());
        const auto steps = collect_steps(expander, initial);
        ASSERT_EQ(steps.size(), 1);
        if (empty)
        {
            EXPECT_EQ(steps.front().status, kr::ps::ProgramOutcome::NO_APPLICABLE_ACTION);
            EXPECT_EQ(task_context->search_context->state_repository->template size<::tyr::planning::State<Kind>>(), 1);
        }
        else
        {
            EXPECT_EQ(steps.front().status, kr::ps::ProgramOutcome::APPLIED);
            ASSERT_TRUE(steps.front().planning_successor.has_value());
            EXPECT_TRUE(runir::datasets::label_binding(steps.front().planning_successor.value().label()).template resolve<tyr::formalism::Object>().empty());
            EXPECT_TRUE(is_planning_goal(expander, kr::ps::ext::planning_state(steps.front().get_target())));
            EXPECT_THROW(collect_steps(expander, steps.front().get_target()), std::logic_error);
            EXPECT_THROW(kr::ps::ext::find_solution(task_context, program, kr::ps::ext::ProgramSearchOptions<Kind> {}), std::invalid_argument);
        }
    }
}

template<tyr::TaskKind Kind>
void expect_callback_expansion_counts()
{
    for (const auto rule_kind : { "load", "choose", "do", "sketch" })
    {
        SCOPED_TRACE(rule_kind);
        const auto binding = std::string(rule_kind) == "load" || std::string(rule_kind) == "choose";
        const auto body = binding ? fmt::format("(:{} (:conditions) (:concept Ball) (:register (:concept r)))", rule_kind) :
                          std::string(rule_kind) == "do" ?
                                    R"((:do (:conditions) (:action "pick") (:arguments Ball Room Gripper) (:effects (decreases Free))))" :
                                    R"((:sketch (:conditions) (:effects (decreases Free))))";
        const auto source = fmt::format(R"(
(:module (:symbol selection) (:arguments) (:registers (:concept r))
  (:entry source) (:memory source target)
  (:features
    (:concept (:symbol Ball) (:expression (c_atomic_state "ball")))
    (:concept (:symbol Room) (:expression (c_atomic_state "room")))
    (:concept (:symbol Gripper) (:expression (c_atomic_state "gripper")))
    (:numerical (:symbol Free) (:expression (n_count (c_atomic_state "free")))))
  (:rules (:rule (:symbol select) (:expression (:source-memory source) (:target-memory target) {0}))))
)",
                                        body);
        auto counts = urd::Store<urd::sequence<size_t>> {};
        auto state_counts = urd::Store<urd::sequence<size_t>> {};
        auto binding_counts = urd::Store<urd::sequence<size_t>> {};
        auto first_bindings = urd::Store<urd::sequence<urd::Store<urd::sequence<std::string>>>> {};
        for (const auto complete : { true, false })
        {
            const auto task_context =
                create_task_context<Kind>(benchmark_path("classical/tests/gripper/domain.pddl"), benchmark_path("classical/tests/gripper/test-1.pddl"));
            auto& repository = *task_context->domain_context->ext_repository;
            const auto module_ = kr::ps::ext::dl::parse_module(source, task_context->search_context->task->domain().domain(), repository);
            const auto program = create_program(repository, module_, { module_ });
            auto expander = kr::ps::ext::SuccessorExpander<Kind>(task_context, program);
            const auto planning_node = initial_planning_node(expander);
            const auto initial = expander.initial_state(planning_node.state());
            const auto steps = collect_steps(expander, initial, !complete);
            counts.push_back(steps.size());
            state_counts.push_back(task_context->search_context->state_repository->template size<::tyr::planning::State<Kind>>() - 1);
            if constexpr (std::same_as<Kind, tyr::LiftedTag>)
            {
                const auto& task = task_context->search_context->task;
                size_t count = 0;
                for (const auto action : task->domain().domain().actions())
                    count += task->repository()->template size<ygg::Row<tyr::formalism::ActionVariant<tyr::LiftedTag>>>(action.index());
                binding_counts.push_back(count);
            }
            ASSERT_FALSE(steps.empty());
            EXPECT_EQ(steps.front().status, kr::ps::ProgramOutcome::APPLIED);
            auto first = urd::Store<urd::sequence<std::string>> {};
            if (binding)
                first.push_back(
                    std::string(steps.front().get_target().module_state().registers().template values<kr::dl::ConceptTag>()[0].value().name().str()));
            else
                for (const auto object : runir::datasets::label_binding(steps.front().planning_successor->label()).template resolve<tyr::formalism::Object>())
                    first.push_back(std::string(object.name().str()));
            first_bindings.push_back(std::move(first));
        }
        EXPECT_EQ(first_bindings[0], first_bindings[1]);
        EXPECT_GT(counts[0], 1);
        EXPECT_EQ(counts[1], std::string(rule_kind) == "choose" ? counts[0] : 1);
        if (binding)
        {
            EXPECT_EQ(state_counts[0], 0);
            EXPECT_EQ(state_counts[1], 0);
        }
        else
        {
            EXPECT_LT(state_counts[1], state_counts[0]);
            if constexpr (std::same_as<Kind, tyr::LiftedTag>)
            {
                EXPECT_LT(binding_counts[1], binding_counts[0]);
            }
            if (std::string(rule_kind) == "do")
            {
                EXPECT_EQ(state_counts[0], 4);
                EXPECT_EQ(state_counts[1], 1);
                if constexpr (std::same_as<Kind, tyr::LiftedTag>)
                {
                    EXPECT_EQ(binding_counts[0], 4);
                    EXPECT_EQ(binding_counts[1], 1);
                }
            }
        }
    }
}

}  // namespace runir::tests

#endif
