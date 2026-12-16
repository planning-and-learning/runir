// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"
#include "kr/policy/module_fixtures.hpp"
#include "planning_fixtures.hpp"
#include "record_copy.hpp"
#include "successor_fixtures.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <limits>
#include <ranges>
#include <runir/kr/relational/syntax/repository.hpp>
#include <runir/kr/description_logic/semantics/denotation_repository.hpp>
#include <runir/kr/description_logic/semantics/evaluation.hpp>
#include "runir/kr/policy/semantics/program_executor_detail.hpp"
#include "runir/kr/policy/semantics/successor_expander_impl.hpp"
#include <runir/kr/policy/syntax/module_factory.hpp>
#include <runir/kr/policy/syntax/parser.hpp>
#include <runir/kr/policy/analysis/structural_termination.hpp>
#include <runir/kr/policy/semantics/execution_storage.hpp>
#include <runir/kr/policy/syntax/formatter.hpp>
#include <runir/kr/policy/semantics/program_executor.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/task_context.hpp>
#include <runir/kr/classifier/syntax/parser.hpp>

#include <stdexcept>
#include <string>
#include <tyr/planning/successors/successor_generator.hpp>
#include <urd/elements/content.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/slots/slots.hpp>
#include <urd/repr/values/std_set.hpp>
#include <urd/repr/values/unordered_flat_set.hpp>
#include <urd/store.hpp>
#include <utility>
#include <yggdrasil/serialization/json.hpp>

namespace runir::tests
{

TEST(RunirTests, ProgramStatusesToString)
{
    using kr::policy::ProgramOutcome;
    EXPECT_EQ(kr::policy::to_string(ProgramOutcome::APPLIED), "applied");
    EXPECT_EQ(kr::policy::to_string(ProgramOutcome::RESTORED_CALLER), "restored_caller");
    EXPECT_EQ(kr::policy::to_string(ProgramOutcome::FAILURE), "failure");
    EXPECT_EQ(kr::policy::to_string(ProgramOutcome::NO_APPLICABLE_ACTION), "no_applicable_action");
    EXPECT_EQ(kr::policy::to_string(ProgramOutcome::MALFORMED_CALL), "malformed_call");
    EXPECT_THROW((void) kr::policy::to_string(static_cast<ProgramOutcome>(255)), std::invalid_argument);
}

TEST(RunirTests, PolicyFindSolutionTreatsClassifierMatchesAsTerminalFailures)
{
    auto search_context = make_gripper_ground_context();
    auto task = search_context->task;
    auto task_context = kr::TaskContext<tyr::GroundTag>::create(kr::DomainContext::create(task->domain()), search_context);

    auto description_logic_repository = task_context->domain_context->policy_repository->get<runir::kr::features::Repository>().pointer<runir::kr::description_logic::Repository>();
    auto repository = task_context->domain_context->policy_repository;
    const auto module_ =
        kr::policy::parse_module(read_fixture("kr/policy/executor/find_solution_treats_classifier_matches_as_terminal_failures/module.module"),
                                      task->domain().domain(),
                                      *repository);
    const auto program = create_program(*repository, module_, { module_ });

    auto classifier_repository = task_context->domain_context->policy_repository;
    const auto classifier = kr::classifier::parse_classifier(read_fixture("kr/classifier/always.classifier"), task->domain().domain(), *classifier_repository);

    auto options = kr::policy::ProgramSearchOptions<tyr::GroundTag> {};
    EXPECT_THROW((void) kr::policy::find_solution(kr::TaskContextPtr<tyr::GroundTag> {}, program, options), std::invalid_argument);
    options.classifier = classifier;
    EXPECT_THROW((void) kr::policy::find_solution(kr::TaskContextPtr<tyr::GroundTag> {}, program, options), std::invalid_argument);
    const auto result = kr::policy::find_solution(task_context, program, options);

    EXPECT_EQ(result.status, kr::policy::ProofStatus::FAILURE);
    ASSERT_TRUE(result.graph);
    ASSERT_EQ(result.graph->num_vertices(), 1);
    EXPECT_EQ(result.graph->num_edges(), 0);
    ASSERT_EQ(result.deadend_states.size(), 1);
    EXPECT_TRUE(result.open_states.empty());
    const auto& label = result.graph->vertex_value(result.deadend_states.front());
    EXPECT_FALSE(label.is_goal);
    EXPECT_FALSE(label.is_alive);
    EXPECT_TRUE(label.is_unsolvable);
    EXPECT_EQ(label.program_state.module_state().memory_state().name(), "source");
    EXPECT_EQ(result.statistics.num_expanded, 0);
    EXPECT_EQ(result.statistics.num_generated, 0);
    // The classifier's one Boolean feature, (b_const true), is evaluated once: its value interned once.
    EXPECT_EQ(task_context->description_logic_denotation_repository->size<kr::description_logic::semantics::Denotation<kr::description_logic::BooleanTag>>(), 1);
}

namespace
{
/// A two-memory module of Gripper whose one rule, from `source` to `target`, is `rule`; `target` has no rules.
kr::policy::ProgramView one_rule_program(kr::policy::Repository& repository, tyr::formalism::DomainView domain, const std::string& rule)
{
    const auto description = std::string(R"((:module (:symbol module) (:arguments) (:registers) (:entry source) (:memory source target) (:features)
        (:rules (:rule (:symbol only) (:expression (:source-memory source) (:target-memory target) )")
                             + rule + "))))";
    const auto module_ = kr::policy::parse_module(description, domain, repository);
    return create_program(repository, module_, { module_ });
}
}  // namespace

TEST(RunirTests, PolicyRuleWithoutEffectsPermitsEveryTransition)
{
    auto search_context = make_gripper_ground_context();
    auto task = search_context->task;
    auto task_context = kr::TaskContext<tyr::GroundTag>::create(kr::DomainContext::create(task->domain()), search_context);
    const auto program = one_rule_program(*task_context->domain_context->policy_repository, task->domain().domain(), "(:policy (:conditions) (:effects))");

    auto options = kr::policy::ProgramSearchOptions<tyr::GroundTag> {};
    options.universal = true;
    const auto result = kr::policy::find_solution(task_context, program, options);

    // One step, by every applicable action of the initial state.
    auto& generator = *search_context->successor_generator;
    auto& states = *search_context->state_repository;
    const auto initial = states.initial_node(*search_context->axiom_evaluator).state().unpack().pack();
    const auto node = tyr::planning::OwnedNodeBuilderView<tyr::GroundTag>(tyr::planning::keyed_node<tyr::GroundTag>(initial.index(), 0), &states);
    const auto actions = generator.applicable_actions(node);
    auto num_actions = std::size_t { 0 };
    generator.for_each_applicable_action_binding(actions,
                                                 [&](auto)
                                                 {
                                                     ++num_actions;
                                                     return true;
                                                 });
    ASSERT_GT(num_actions, 0);
    ASSERT_TRUE(result.graph);
    EXPECT_EQ(result.graph->num_edges(), num_actions);
    EXPECT_EQ(result.statistics.num_generated, num_actions);
}

TEST(RunirTests, PolicyControlRuleMovesMemoryWithoutAPlanningStep)
{
    auto search_context = make_gripper_ground_context();
    auto task = search_context->task;
    auto task_context = kr::TaskContext<tyr::GroundTag>::create(kr::DomainContext::create(task->domain()), search_context);
    const auto program = one_rule_program(*task_context->domain_context->policy_repository, task->domain().domain(), "(:control (:conditions))");

    auto options = kr::policy::ProgramSearchOptions<tyr::GroundTag> {};
    options.universal = true;
    const auto result = kr::policy::find_solution(task_context, program, options);

    // One successor, the move itself: the target keeps the planning state.
    ASSERT_TRUE(result.graph);
    EXPECT_EQ(result.statistics.num_generated, 1);
    ASSERT_EQ(result.graph->num_vertices(), 2);
    ASSERT_EQ(result.graph->num_edges(), 1);
    const auto& first = result.graph->vertex_value(0);
    const auto& second = result.graph->vertex_value(1);
    EXPECT_NE(first.program_state.module_state().memory_state().name(), second.program_state.module_state().memory_state().name());
    EXPECT_EQ(first.program_state.state().index(), second.program_state.state().index());
}

TEST(RunirTests, PolicyFindSolutionRejectsNonterminatingPaperModules)
{
    const auto domain = benchmark_path("classical/profiling/blocksworld-large-simple/domain.pddl");
    const auto task_file = benchmark_path("classical/profiling/blocksworld-large-simple/p-100-2.pddl");
    auto search_context = make_ground_context(domain, task_file);
    auto task = search_context->task;
    auto task_context = kr::TaskContext<tyr::GroundTag>::create(kr::DomainContext::create(task->domain()), search_context);

    auto description_logic_repository = task_context->domain_context->policy_repository->get<runir::kr::features::Repository>().pointer<runir::kr::description_logic::Repository>();
    auto repository = task_context->domain_context->policy_repository;

    const auto program = kr::policy::ModuleFactory::create_bonet_et_al_icaps2024_program(task->domain().domain(), *repository);
    ASSERT_EQ(program.modules().size(), 5);

    ASSERT_FALSE(kr::policy::structural_termination(program).is_terminating());
    for (const auto universal : { false, true })
    {
        auto options = kr::policy::ProgramSearchOptions<tyr::GroundTag> {};
        options.universal = universal;
        EXPECT_THROW((void) kr::policy::find_solution(task_context, program, options), std::invalid_argument);
    }
}

TEST(RunirTests, PolicyFindSolutionRejectsCyclesBeforeInterningStates)
{
    auto search_context = make_gripper_ground_context();
    auto task = search_context->task;
    auto task_context = kr::TaskContext<tyr::GroundTag>::create(kr::DomainContext::create(task->domain()), search_context);

    auto description_logic_repository = task_context->domain_context->policy_repository->get<runir::kr::features::Repository>().pointer<runir::kr::description_logic::Repository>();
    auto repository = task_context->domain_context->policy_repository;
    const auto module_ =
        kr::policy::parse_module(read_fixture("kr/policy/executor/find_solution_reports_the_complete_three_state_cycle/module.module"),
                                      task->domain().domain(),
                                      *repository);
    const auto program = create_program(*repository, module_, { module_ });

    ASSERT_FALSE(kr::policy::structural_termination(program).is_terminating());
    for (const auto universal : { false, true })
    {
        auto options = kr::policy::ProgramSearchOptions<tyr::GroundTag> {};
        options.universal = universal;
        try
        {
            (void) kr::policy::find_solution(task_context, program, options);
            FAIL() << "a cyclic program must be rejected";
        }
        catch (const std::invalid_argument& error)
        {
            EXPECT_STREQ(error.what(), "policy find_solution requires a structurally terminating program.");
        }
        EXPECT_EQ(task_context->execution_repository->size<kr::policy::ProgramState<tyr::GroundTag>>(), 0);
    }
}

TEST(RunirTests, PolicyFindSolutionThrowsOnCycleWhenAsked)
{
    auto search_context = make_gripper_ground_context();
    auto task = search_context->task;
    auto task_context = kr::TaskContext<tyr::GroundTag>::create(kr::DomainContext::create(task->domain()), search_context);
    auto& repository = *task_context->domain_context->policy_repository;
    const auto module_ =
        kr::policy::parse_module(read_fixture("kr/policy/executor/find_solution_reports_the_complete_three_state_cycle/module.module"),
                                      task->domain().domain(),
                                      repository);
    const auto cyclic = create_program(repository, module_, { module_ });
    const auto acyclic = one_rule_program(repository, task->domain().domain(), "(:control (:conditions))");

    for (const auto mode : { kr::policy::StateMemorization::ALL, kr::policy::StateMemorization::NONE, kr::policy::StateMemorization::CHOICE })
    {
        for (const auto universal : { false, true })
        {
            SCOPED_TRACE(fmt::format("mode={} universal={}", static_cast<int>(mode), universal));
            auto options = kr::policy::ProgramSearchOptions<tyr::GroundTag> {};
            options.state_memorization = mode;
            options.universal = universal;
            options.throw_on_cycle = true;
            try
            {
                (void) kr::policy::find_solution(task_context, cyclic, options);
                FAIL() << "the search must reach the cycle";
            }
            catch (const std::runtime_error& error)
            {
                EXPECT_STREQ(error.what(), "policy find_solution reached a state on its current path: the program has a cycle.");
            }
            const auto result = kr::policy::find_solution(task_context, acyclic, options);
            ASSERT_TRUE(result.graph);
            EXPECT_EQ(result.graph->num_vertices(), 2);
        }
    }
}

TEST(RunirTests, PolicyExecutorFixtureOutcomesMatch)
{
    const auto domain = benchmark_path("classical/profiling/blocksworld-large-simple/domain.pddl");
    const auto task_file = benchmark_path("classical/profiling/blocksworld-large-simple/p-100-2.pddl");
    auto search_context = make_ground_context(domain, task_file);
    auto task = search_context->task;
    auto task_context = kr::TaskContext<tyr::GroundTag>::create(kr::DomainContext::create(task->domain()), search_context);
    const auto suite = load_fixture_json("kr/policy/execution.json");
    const auto& cases = ygg::common::as_array(ygg::common::require_member(ygg::common::as_object(suite, "suite"), "cases", "suite"), "suite.cases");

    for (const auto& value : cases)
    {
        const auto& test_case = ygg::common::as_object(value, "case");
        const auto program = kr::policy::parse_program(read_fixture(ygg::common::as_string(test_case, "program_file", "case")),
                                                            task->domain().domain(),
                                                            *task_context->domain_context->policy_repository);
        auto options = kr::policy::ProgramSearchOptions<tyr::GroundTag>();
        options.universal = ygg::common::as_bool(test_case, "universal", "case");
        if (ygg::common::as_string(test_case, "name", "case") == "load_deadend")
        {
            EXPECT_THROW((void) kr::policy::find_solution(task_context, program, options), std::invalid_argument);
            continue;
        }

        const auto result = kr::policy::find_solution(task_context, program, options);

        const auto status = ygg::common::as_string(test_case, "status", "case");
        EXPECT_EQ(kr::policy::to_string(result.status), status);
        ASSERT_TRUE(result.graph);
        EXPECT_EQ(result.graph->num_vertices(), ygg::common::as_size(test_case, "num_vertices", "case"));
        EXPECT_EQ(result.graph->num_edges(), ygg::common::as_size(test_case, "num_edges", "case"));
        EXPECT_EQ(result.deadend_states.size(), ygg::common::as_size(test_case, "num_deadends", "case"));
        EXPECT_EQ(!result.open_states.empty(), ygg::common::as_bool(test_case, "has_open_states", "case"));
    }
}

namespace
{

std::string choice_module(const std::string& name, const std::string& rules)
{
    return "(:module (:symbol " + name + R"()
        (:arguments) (:registers (:concept r0) (:concept r1))
        (:entry m0) (:memory m0 m1 m2 m3 m4 m5 m6 m7)
        (:features
            (:relation (:symbol Candidates) (:expression (c_atomic_state "candidate")))
            (:relation (:symbol All) (:expression (c_top)))
            (:relation (:symbol Empty) (:expression (c_bot)))
            (:relation (:symbol Here) (:expression (c_atomic_state "at")))
            (:relation (:symbol Goal) (:expression (c_atomic_goal "at" true)))
            (:relation (:symbol R) (:expression (c_register r0)))
            (:boolean (:symbol Bad) (:expression (b_nonempty (c_and (c_register r0) (c_atomic_state "bad")))))
            (:boolean (:symbol Same) (:expression (b_nonempty (c_and (c_register r0) (c_register r1))))))
        (:rules )"
           + rules + "))";
}

std::string choice_rule(const std::string& name, const std::string& source, const std::string& target, const std::string& body)
{ return "(:rule (:symbol " + name + ") (:expression (:source-memory " + source + ") (:target-memory " + target + ") " + body + "))"; }

std::string choose_candidates() { return "(:choose (:conditions) (:relation Candidates) (:register (:concept r0)))"; }

std::string choose_empty() { return "(:choose (:conditions) (:relation Empty) (:register (:concept r0)))"; }

std::string move_to_register() { return R"((:do (:conditions) (:action "move") (:arguments Here R) (:effects)))"; }

std::string move_to_goal() { return R"((:do (:conditions) (:action "move") (:arguments Here Goal) (:effects)))"; }

std::string backtrack_rule(const std::string& name, const std::string& source, const std::string& conditions = "")
{ return "(:rule (:symbol " + name + ") (:expression (:source-memory " + source + ") (:backtrack (:conditions " + conditions + "))))"; }

template<tyr::TaskKind Kind>
void check_and_backtracking()
{
    using Status = kr::policy::ProofStatus;
    using Mode = kr::policy::StateMemorization;
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/policy/choose";
    const auto search = [&]
    {
        if constexpr (std::same_as<Kind, tyr::GroundTag>)
            return make_ground_context(directory / "domain.pddl", directory / "task.pddl");
        else
            return make_lifted_context(directory / "domain.pddl", directory / "task.pddl");
    }();
    auto context = kr::TaskContext<Kind>::create(kr::DomainContext::create(search->task->domain()), search);
    auto& repository = *context->domain_context->policy_repository;
    const auto run = [&](const std::string& name, const std::string& rules, const kr::policy::ProgramSearchOptions<Kind>& options)
    {
        const auto module_ = kr::policy::parse_module(choice_module(name, rules), search->task->domain().domain(), repository);
        return kr::policy::find_solution(context, create_program(repository, module_, { module_ }), options);
    };
    const auto skip = std::string("(:control (:conditions))");
    const auto load_good = std::string("(:load (:conditions) (:relation Candidates) (:register (:concept r0)) (:effects (negative Bad)))");
    const auto finish = choice_rule("move", "m4", "m5", move_to_register()) + choice_rule("finish", "m5", "m6", move_to_goal());
    // Both ends fail: greedy takes the first, while exhaustive LIFO traversal tries the last before the successful middle.
    const auto branches = choice_rule("first-failure", "m0", "m1", skip) + choice_rule("middle-success", "m0", "m2", skip)
                          + choice_rule("last-failure", "m0", "m3", skip) + choice_rule("load-good", "m2", "m4", load_good) + finish;
    const auto guarded = branches + backtrack_rule("reject-first", "m1") + backtrack_rule("reject-last", "m3");
    const auto failed = choice_rule("first", "m0", "m1", skip) + choice_rule("second", "m0", "m3", skip);
    const auto mixed = branches + choice_rule("empty", "m0", "m7", choose_empty()) + choice_rule("untried", "m0", "m7", choose_candidates());
    const auto choose_fallback = choice_rule("ordinary-failure", "m0", "m1", skip) + choice_rule("choose", "m0", "m4", choose_candidates()) + finish;

    for (const auto mode : { Mode::NONE, Mode::CHOICE, Mode::ALL })
    {
        SCOPED_TRACE(static_cast<int>(mode));
        auto options = kr::policy::ProgramSearchOptions<Kind> {};
        EXPECT_FALSE(options.and_backtracking);
        options.state_memorization = mode;
        EXPECT_EQ(run("greedy-ordinary", branches, options).status, Status::FAILURE);

        options.and_backtracking = true;
        const auto result = run("exhaustive-ordinary", branches, options);
        ASSERT_EQ(result.status, Status::SUCCESS);
        ASSERT_TRUE(result.plan);
        EXPECT_EQ(result.plan->length(), 2);
        EXPECT_EQ(result.statistics.num_expanded, 5);
        EXPECT_EQ(result.statistics.num_generated, 6);
        EXPECT_EQ(result.statistics.choice_depth, 0);
        EXPECT_EQ(result.statistics.choice_width, 0);
        ASSERT_TRUE(result.graph);
        EXPECT_TRUE(result.deadend_states.empty());
        EXPECT_EQ(result.open_states.size(), mode == Mode::ALL ? 1 : 0);

        const auto pruned = run("exhaustive-guarded", guarded, options);
        EXPECT_EQ(pruned.status, Status::SUCCESS);
        EXPECT_EQ(pruned.statistics.num_expanded, 5);
        EXPECT_EQ(pruned.deadend_states.size(), mode == Mode::ALL ? 1 : 0);
        const auto rejected = run("exhaustive-root-guard", branches + backtrack_rule("reject-root", "m0"), options);
        EXPECT_EQ(rejected.status, Status::FAILURE);
        EXPECT_EQ(rejected.statistics.num_generated, 0);
        EXPECT_EQ(rejected.deadend_states.size(), 1);

        const auto all_failed = run("exhaustive-failure", failed, options);
        EXPECT_EQ(all_failed.status, Status::FAILURE);
        EXPECT_FALSE(all_failed.plan);
        EXPECT_EQ(all_failed.statistics.num_expanded, 3);

        // Ordinary success discards both pending buffers; an empty alternative must not mark the successful source dead.
        const auto mixed_result = run("exhaustive-mixed", mixed, options);
        ASSERT_EQ(mixed_result.status, Status::SUCCESS);
        EXPECT_EQ(mixed_result.statistics.num_expanded, 5);
        EXPECT_EQ(mixed_result.statistics.num_generated, 6);
        EXPECT_EQ(mixed_result.statistics.choice_width, 0);
        EXPECT_TRUE(mixed_result.deadend_states.empty());
        const auto chosen = run("exhaustive-choice-fallback", choose_fallback, options);
        EXPECT_EQ(chosen.status, Status::SUCCESS);
        ASSERT_TRUE(chosen.plan);
        EXPECT_EQ(chosen.plan->length(), 2);
        EXPECT_EQ(chosen.statistics.num_expanded, 6);
        EXPECT_EQ(chosen.statistics.choice_width, 2);

        options.universal = true;
        const auto universal = run("exhaustive-universal", branches, options);
        EXPECT_EQ(universal.status, Status::FAILURE);
        EXPECT_FALSE(universal.plan);
        options.universal = false;
        options.max_num_states = 1;
        EXPECT_EQ(run("exhaustive-state-limit", branches, options).status, Status::OUT_OF_STATES);
        options.max_num_states = std::numeric_limits<ygg::uint_t>::max();
        options.max_time = std::chrono::steady_clock::duration::zero();
        EXPECT_EQ(run("exhaustive-time-limit", branches, options).status, Status::OUT_OF_TIME);
    }
}

template<typename Policy>
void check_backtrack_evaluation_policy(const kr::TaskContextPtr<tyr::GroundTag>& context,
                                       kr::policy::ProgramView program,
                                       kr::policy::ProgramStateView<tyr::GroundTag> bad,
                                       kr::policy::ProgramStateView<tyr::GroundTag> good)
{
    using Kind = tyr::GroundTag;
    using Step = kr::policy::ProgramStep<Kind>;
    using Outcome = kr::policy::ProgramOutcome;
    auto expander = kr::policy::SuccessorExpander<Kind, kr::policy::InternedExecutionStorage<Kind>, Policy>(context, program);
    // Revisit an earlier binding after a different register value, as DFS backtracking does.
    for (const auto source : { bad, good, bad })
    {
        const bool reject = source == bad;
        auto statistics = kr::policy::ProgramSearchStatistics {};
        auto steps = urd::Store<urd::sequence<Step>> {};
        EXPECT_TRUE(expander.for_each_successor(
            source,
            statistics,
            [&](auto outcome)
            {
                if constexpr (std::same_as<decltype(outcome), Step>)
                    steps.push_back(std::move(outcome));
                else
                    ADD_FAILURE() << "No Choose rule is applicable at these states.";
                return true;
            },
            [] { return false; }));
        ASSERT_EQ(steps.size(), 1);
        EXPECT_EQ(steps.front().status, reject ? Outcome::FAILURE : Outcome::APPLIED);
        EXPECT_EQ(statistics.num_generated, reject ? 0 : 1);
        if (reject)
        {
            EXPECT_EQ(steps.front().target, source);
            EXPECT_FALSE(steps.front().state_transition);
        }
    }
}

}  // namespace

TEST(RunirTests, PolicyAndBacktrackingInGroundExecution) { check_and_backtracking<tyr::GroundTag>(); }

TEST(RunirTests, PolicyAndBacktrackingInLiftedExecution) { check_and_backtracking<tyr::LiftedTag>(); }

namespace
{

template<tyr::TaskKind Kind>
void check_ordinary_execution_keeps_complete_graph()
{
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/policy/choose";
    auto search_context = [&]()
    {
        if constexpr (std::same_as<Kind, tyr::GroundTag>)
            return make_ground_context(directory / "domain.pddl", directory / "task.pddl");
        else
            return make_lifted_context(directory / "domain.pddl", directory / "task.pddl");
    }();
    const auto task = search_context->task;
    auto context = kr::TaskContext<Kind>::create(kr::DomainContext::create(task->domain()), search_context);
    auto& repository = *context->domain_context->policy_repository;
    const auto classifier = kr::classifier::parse_classifier(
        R"((:classifier (:symbol bad-location)
            (:features (:boolean (:symbol bad) (:expression (b_nonempty (c_and (c_atomic_state "at") (c_atomic_state "bad"))))))
            (:expression (or (and bad)))))",
        task->domain().domain(),
        *context->domain_context->policy_repository);
    const auto skip = std::string("(:control (:conditions))");
    const auto load = std::string("(:load (:conditions) (:relation Candidates) (:register (:concept r0)))");

    for (const auto diamond : { false, true })
    {
        SCOPED_TRACE(diamond);
        const auto rules = diamond ? choice_rule("left", "m0", "m1", skip) + choice_rule("right", "m0", "m2", skip) + choice_rule("join-left", "m1", "m3", skip)
                                         + choice_rule("join-right", "m2", "m3", skip) + choice_rule("load", "m3", "m4", load)
                                         + choice_rule("move", "m4", "m5", move_to_register()) + choice_rule("finish", "m5", "m6", move_to_goal()) :
                                     choice_rule("first", "m0", "m1", skip) + choice_rule("parallel", "m0", "m1", skip) + choice_rule("load", "m1", "m2", load)
                                         + choice_rule("move", "m2", "m3", move_to_register()) + choice_rule("finish", "m3", "m4", move_to_goal());
        const auto module_ = kr::policy::parse_module(choice_module("ordinary", rules), task->domain().domain(), repository);
        const auto program = create_program(repository, module_, { module_ });

        auto options = kr::policy::ProgramSearchOptions<Kind> {};
        const auto greedy = kr::policy::find_solution(context, program, options);
        EXPECT_EQ(greedy.status, kr::policy::ProofStatus::FAILURE);
        ASSERT_TRUE(greedy.graph);
        EXPECT_EQ(greedy.graph->num_vertices(), diamond ? 5 : 4);
        EXPECT_EQ(greedy.graph->num_edges(), diamond ? 4 : 3);
        EXPECT_EQ(greedy.open_states.size(), 1);
        EXPECT_TRUE(greedy.deadend_states.empty());
        EXPECT_FALSE(greedy.plan);

        options.universal = true;
        for (const auto classify : { false, true })
        {
            SCOPED_TRACE(classify);
            options.classifier = classify ? std::optional(classifier) : std::nullopt;
            const auto complete = kr::policy::find_solution(context, program, options);
            EXPECT_EQ(complete.status, kr::policy::ProofStatus::FAILURE);
            ASSERT_TRUE(complete.graph);
            EXPECT_EQ(complete.graph->num_vertices(), diamond ? 9 : 7);
            EXPECT_EQ(complete.graph->num_edges(), diamond ? 9 : 7);
            EXPECT_EQ(complete.graph->out_degree(0), 2);
            EXPECT_EQ(complete.open_states.size(), classify ? 0 : 1);
            EXPECT_EQ(complete.deadend_states.size(), classify ? 1 : 0);
            EXPECT_FALSE(complete.plan);
            auto goals = 0;
            for (const auto vertex : complete.graph->vertices())
                goals += complete.graph->vertex_value(vertex).is_goal;
            EXPECT_EQ(goals, 1);  // A failing load outcome must not prevent exploration of the other outcome.
            const auto& failures = classify ? complete.deadend_states : complete.open_states;
            ASSERT_EQ(failures.size(), 1);
            const auto& failure = complete.graph->vertex_value(failures.front());
            EXPECT_FALSE(failure.is_goal);
            EXPECT_EQ(failure.is_alive, !classify);
            EXPECT_EQ(failure.is_unsolvable, classify);
            EXPECT_EQ(failure.program_state.module_state().registers().template values<kr::description_logic::ConceptTag>()[0].value().name(), "bad");

            const auto& first = complete;
            const auto second = kr::policy::find_solution(context, program, options);
            EXPECT_EQ(second.status, first.status);
            ASSERT_TRUE(first.graph);
            ASSERT_TRUE(second.graph);
            ASSERT_EQ(first.graph->num_vertices(), second.graph->num_vertices());
            ASSERT_EQ(first.graph->num_edges(), second.graph->num_edges());
            EXPECT_EQ(first.open_states, second.open_states);
            EXPECT_EQ(first.deadend_states, second.deadend_states);
            for (const auto vertex : first.graph->vertices())
                EXPECT_TRUE(first.graph->vertex_value(vertex) == second.graph->vertex_value(vertex));
            for (const auto edge : std::views::iota(std::size_t { 0 }, first.graph->num_edges()))
            {
                EXPECT_EQ(first.graph->source(edge), second.graph->source(edge));
                EXPECT_EQ(first.graph->target(edge), second.graph->target(edge));
                EXPECT_TRUE(first.graph->edge_value(edge) == second.graph->edge_value(edge));
            }
        }
    }
}

}  // namespace

TEST(RunirTests, PolicyOrdinaryGroundExecutionKeepsCompleteGraph) { check_ordinary_execution_keeps_complete_graph<tyr::GroundTag>(); }

TEST(RunirTests, PolicyOrdinaryLiftedExecutionKeepsCompleteGraph) { check_ordinary_execution_keeps_complete_graph<tyr::LiftedTag>(); }

namespace
{

}  // namespace

namespace
{

template<tyr::TaskKind Kind>
void check_transient_builder_values_and_reuse()
{
    static_assert(kr::description_logic::semantics::RegisterValuesViewConcept<kr::description_logic::semantics::RegisterValuesView>);
    static_assert(kr::description_logic::semantics::RegisterValuesViewConcept<kr::description_logic::semantics::RegisterValuesDataView>);
    static_assert(urd::ViewOf<kr::policy::ProgramStateView<Kind>, kr::policy::ProgramState<Kind>>);
    static_assert(urd::ViewOf<kr::policy::ProgramStateBuilderView<Kind>, kr::policy::ProgramState<Kind>>);
    static_assert(kr::description_logic::semantics::RegisterValuesViewConcept<kr::description_logic::semantics::RegisterValuesView&>);
    static_assert(kr::description_logic::semantics::RegisterValuesViewConcept<const kr::description_logic::semantics::RegisterValuesDataView&>);
    static_assert(!kr::description_logic::semantics::RegisterValuesViewConcept<volatile kr::description_logic::semantics::RegisterValuesView&>);
    static_assert(urd::ReadsAs<kr::policy::ModuleStateView&, kr::policy::ModuleState>);
    static_assert(urd::ReadsAs<const kr::policy::ModuleStateBuilderView&, kr::policy::ModuleState>);
    static_assert(urd::ViewOf<kr::policy::ProgramStateView<Kind>&, kr::policy::ProgramState<Kind>>);
    static_assert(urd::ViewOf<const kr::policy::ProgramStateBuilderView<Kind>&, kr::policy::ProgramState<Kind>>);
    constexpr auto has_index = []<typename V>() { return requires(const V& view) { view.index(); }; };
    static_assert(!has_index.template operator()<kr::policy::ProgramStateBuilderView<Kind>>());
    const auto directory = benchmark_path("classical/tests/gripper");
    const auto search = [&]()
    {
        if constexpr (std::same_as<Kind, tyr::GroundTag>)
            return make_ground_context(directory / "domain.pddl", directory / "test-1.pddl");
        else
            return make_lifted_context(directory / "domain.pddl", directory / "test-1.pddl");
    }();
    auto context = kr::TaskContext<Kind>::create(kr::DomainContext::create(search->task->domain()), search);
    auto& repository = *context->domain_context->policy_repository;
    const auto module_ =
        kr::policy::parse_module(read_fixture("kr/policy/executor/find_solution_treats_classifier_matches_as_terminal_failures/module.module"),
                                      search->task->domain().domain(),
                                      repository);
    using ProgramStateBuilder = urd::builder<kr::policy::ProgramState<Kind>, kr::policy::ExecutionRepository<Kind>>;
    using ModuleStateBuilder = urd::builder<kr::policy::ModuleState, kr::policy::ControlRepository>;
    using CallStackView = kr::policy::CallStackView;
    auto& executions = *context->execution_repository;
    auto& controls = *context->control_repository;
    auto& denotations = *context->description_logic_denotation_repository;
    // The pools the built children come from, before the program states that hold them.
    const auto state_pool = [&search] { return search->state_repository->state_builder(); };
    auto register_pool = urd::Store<urd::slots<urd::builder<kr::description_logic::semantics::RegisterValues, runir::kr::description_logic::semantics::DenotationRepository>>> {};
    auto module_pool = urd::Store<urd::slots<ModuleStateBuilder>> {};
    auto pool = urd::Store<urd::slots<ProgramStateBuilder>> {};
    const auto object = [](ygg::uint_t at) { return urd::index<tyr::formalism::Object>(at); };
    using Object = urd::child<tyr::formalism::Object, tyr::formalism::Repository>;
    auto first = pool.make_shared();
    auto& first_state = urd::builder_of(first->state, state_pool);
    auto& first_module = urd::builder_of(first->module_state, module_pool);
    auto& first_registers = urd::builder_of(first_module.registers, register_pool);
    first_module.mod = module_;
    first_module.memory_state = module_.entry_memory_state();
    auto arguments = context->description_logic_builder.template scratch<kr::description_logic::semantics::CallArguments>();
    const auto argument_view = denotations.insert(*arguments).first;
    first_module.arguments = argument_view;
    const auto program_state = urd::resolve(*first, executions);
    // A transient state holds its planning state, its activation and its registers built.
    const auto module_state = urd::built_view(program_state.module_state());
    const auto registers_of = [](const auto& activation) { return urd::built_view(activation.registers()); };
    EXPECT_TRUE(urd::is_interned_as(module_state.mod(), module_));
    EXPECT_TRUE(urd::is_interned_as(module_state.memory_state(), module_.entry_memory_state()));
    const auto planning_state = urd::built_view(program_state.state());
    EXPECT_EQ(&*planning_state.context().task(), search->task.get());
    EXPECT_EQ(&planning_state.numeric_storage().values(), &urd::built(first_state.numeric_storage).values);
    EXPECT_TRUE(urd::is_interned_as(module_state.arguments(), argument_view));
    EXPECT_FALSE(program_state.call_stack());
    first_registers.concept_values.emplace_back(std::in_place, object(0));
    first_registers.role_values.emplace_back(std::in_place, Object(object(0)), Object(object(1)));
    ASSERT_EQ(std::ranges::size(registers_of(module_state).template values<kr::description_logic::ConceptTag>()), 1U);
    auto registered_data = context->description_logic_builder.template builder<kr::description_logic::semantics::RegisterValues>();
    kr::description_logic::semantics::assign(*registered_data, registers_of(module_state));
    const auto registered_registers = denotations.insert(*registered_data, context->description_logic_builder.records()).first;
    const auto built_registers = registers_of(module_state);
    const auto concept_id = kr::description_logic::RegisterIdentifier<kr::description_logic::ConceptTag>(0);
    const auto role_id = kr::description_logic::RegisterIdentifier<kr::description_logic::RoleTag>(0);
    EXPECT_EQ(built_registers.at(concept_id).value().index(), registered_registers.at(concept_id).value().index());
    EXPECT_EQ(&built_registers.at(concept_id).value().context(), &registered_registers.at(concept_id).value().context());
    EXPECT_EQ(built_registers.at(role_id).value().first.index(), registered_registers.at(role_id).value().first.index());
    EXPECT_EQ(built_registers.at(role_id).value().second.index(), registered_registers.at(role_id).value().second.index());
    auto& facts = urd::built(first_state.fact_storage);
    if constexpr (std::same_as<Kind, tyr::GroundTag>)
        facts.values = { 1, 0 };
    else
    {
        facts.indices.insert(ygg::uint_t { 0 });
    }
    urd::built(first_state.numeric_storage).values = { 3.0 };

    // Transient program states use the same interned frames as registered ones: an activation and its caller.
    const auto activation_of = [&](kr::description_logic::semantics::RegisterValuesView values)
    {
        auto data = context->control_builder.template scratch<kr::policy::ModuleState>();
        urd::assign(data->mod, module_.index());
        urd::assign(data->memory_state, module_.entry_memory_state().index());
        urd::assign(data->registers, values.index());
        urd::assign(data->arguments, argument_view.index());
        return controls.insert(*data).first;
    };
    const auto frame_of = [&](kr::policy::ModuleStateView activation, std::optional<CallStackView> caller_)
    {
        auto data = context->control_builder.template scratch<kr::policy::CallStack>();
        urd::assign(data->module_state, activation.index());
        if (caller_.has_value())
            data->caller = caller_->index();
        return controls.insert(*data).first;
    };
    const auto tail = frame_of(activation_of(registered_registers), std::nullopt);
    auto head_registers = urd::data<kr::description_logic::semantics::RegisterValues>();
    kr::description_logic::semantics::assign(head_registers, registers_of(module_state));
    head_registers.concept_values.front() = urd::index<tyr::formalism::Object>(1);
    const auto head_register_values = denotations.insert(head_registers).first;
    const auto head = frame_of(activation_of(head_register_values), tail);
    first->call_stack.emplace() = head.index();
    EXPECT_EQ(frame_of(activation_of(head_register_values), tail).index(), head.index());
    const auto stack = program_state.call_stack();
    ASSERT_TRUE(stack);
    const auto head_frame = urd::interned_view(stack.value());
    EXPECT_EQ(head_frame.index(), head.index());
    EXPECT_TRUE(urd::EqualTo<kr::policy::ModuleView> {}(head_frame.module_state().mod(), module_));
    EXPECT_TRUE(urd::EqualTo<kr::policy::MemoryStateView> {}(head_frame.module_state().memory_state(), module_.entry_memory_state()));
    EXPECT_TRUE(urd::EqualTo<kr::description_logic::semantics::CallArgumentsView> {}(head_frame.module_state().arguments(), argument_view));
    EXPECT_EQ(head_frame.module_state().registers().at(concept_id).value().index(), urd::index<tyr::formalism::Object>(1));
    const auto caller = head_frame.caller();
    ASSERT_TRUE(caller);
    EXPECT_EQ(caller.value().index(), tail.index());
    EXPECT_EQ(caller.value().module_state().registers().at(concept_id).value().index(), urd::index<tyr::formalism::Object>(0));
    EXPECT_FALSE(caller.value().caller());

    // Program copies own their mutable values and share immutable frames. Two copies hold the same values when their
    // planning states, registers and frames do (a module's builder is not compared: modules are recursive kinds).
    using RegistersBuilder = urd::builder<kr::description_logic::semantics::RegisterValues, runir::kr::description_logic::semantics::DenotationRepository>;
    const auto same = [&](const ProgramStateBuilder& lhs, const ProgramStateBuilder& rhs)
    {
        const auto& lhs_module = (*std::get<urd::built_child<kr::policy::ModuleState, kr::policy::ControlRepository>>(lhs.module_state));
        const auto& rhs_module = (*std::get<urd::built_child<kr::policy::ModuleState, kr::policy::ControlRepository>>(rhs.module_state));
        return urd::EqualTo<decltype(lhs.state)> {}(lhs.state, rhs.state)
               && urd::EqualTo<decltype(lhs_module.registers)> {}(lhs_module.registers, rhs_module.registers)
               && std::get<0>(lhs_module.memory_state) == std::get<0>(rhs_module.memory_state) && lhs.call_stack.has_value() == rhs.call_stack.has_value()
               && (!lhs.call_stack.has_value() || std::get<0>(*lhs.call_stack) == std::get<0>(*rhs.call_stack));
    };
    static_assert(urd::EqualityComparableByEqualTo<RegistersBuilder>);
    auto separate = pool.make_shared();
    auto& separate_state = urd::builder_of(separate->state, state_pool);
    auto& separate_module = urd::builder_of(separate->module_state, module_pool);
    auto& separate_registers = urd::builder_of(separate_module.registers, register_pool);
    separate_state.assign(urd::resolve(first_state, *search->state_repository));
    separate_module.mod = module_;
    separate_module.memory_state = module_.entry_memory_state();
    kr::description_logic::semantics::assign(separate_registers, registers_of(module_state));
    separate_module.arguments = argument_view;
    separate->call_stack.emplace() = head.index();
    EXPECT_NE(std::ranges::data(urd::built(separate_state.numeric_storage).values), std::ranges::data(urd::built(first_state.numeric_storage).values));
    EXPECT_NE(std::ranges::data(separate_registers.concept_values), std::ranges::data(first_registers.concept_values));
    EXPECT_EQ(std::get<0>(separate->call_stack.value()), std::get<0>(first->call_stack.value()));
    EXPECT_TRUE(same(*first, *separate));
    EXPECT_EQ(urd::Hash<decltype(first->state)> {}(first->state), urd::Hash<decltype(separate->state)> {}(separate->state));
    urd::built(separate_state.atom_storage).set(urd::index<tyr::formalism::Atom<tyr::GroundTag, tyr::formalism::DerivedTag>>(0));
    EXPECT_TRUE(same(*first, *separate));
    EXPECT_EQ(urd::Hash<decltype(first->state)> {}(first->state), urd::Hash<decltype(separate->state)> {}(separate->state));
    if constexpr (std::same_as<Kind, tyr::GroundTag>)
        urd::built(separate_state.fact_storage).values.front() = 0;
    else
        urd::built(separate_state.fact_storage).indices.erase(0);
    EXPECT_FALSE(same(*first, *separate));
    separate_state.assign(urd::resolve(first_state, *search->state_repository));
    urd::built(separate_state.numeric_storage).values.front() = 4.0;
    EXPECT_EQ(urd::built(first_state.numeric_storage).values.front(), 3.0);
    EXPECT_FALSE(same(*first, *separate));
    separate_state.assign(urd::resolve(first_state, *search->state_repository));
    separate_registers.concept_values.front().emplace(object(1));
    const auto& first_concept = first_registers.concept_values.front();
    ASSERT_TRUE(first_concept.has_value());
    EXPECT_EQ(first_concept.has_value() ? std::get<0>(*first_concept) : urd::index<tyr::formalism::Object>(), urd::index<tyr::formalism::Object>(0));
    EXPECT_FALSE(same(*first, *separate));
    kr::description_logic::semantics::assign(separate_registers, registers_of(module_state));
    separate->call_stack.emplace() = tail.index();
    EXPECT_EQ(urd::interned_view(program_state.call_stack().value()).index(), head.index());
    EXPECT_FALSE(same(*first, *separate));

    // Releasing a program retains its mutable builders and their buffers for reuse.
    const auto slot = separate.get();
    const auto buffer = std::ranges::data(urd::built(separate_state.numeric_storage).values);
    const auto capacity = urd::built(separate_state.numeric_storage).values.capacity();
    const auto concept_buffer = std::ranges::data(separate_registers.concept_values);
    const auto role_buffer = std::ranges::data(separate_registers.role_values);
    separate = {};
    auto reused = pool.make_shared();
    EXPECT_EQ(reused.get(), slot);
    auto& reused_state = urd::builder_of(reused->state, state_pool);
    auto& reused_module = urd::builder_of(reused->module_state, module_pool);
    auto& reused_registers = urd::builder_of(reused_module.registers, register_pool);
    EXPECT_EQ(std::ranges::data(urd::built(reused_state.numeric_storage).values), buffer);
    EXPECT_EQ(urd::built(reused_state.numeric_storage).values.capacity(), capacity);
    EXPECT_EQ(std::ranges::data(reused_registers.concept_values), concept_buffer);
    EXPECT_EQ(std::ranges::data(reused_registers.role_values), role_buffer);
    EXPECT_EQ(caller.value().module_state().registers().at(concept_id).value().index(), urd::index<tyr::formalism::Object>(0));
}

}  // namespace

TEST(RunirTests, PolicyGroundPlanningBuildersOwnValuesAndReuseBuffers) { check_transient_builder_values_and_reuse<tyr::GroundTag>(); }

TEST(RunirTests, PolicyLiftedPlanningBuildersOwnValuesAndReuseBuffers) { check_transient_builder_values_and_reuse<tyr::LiftedTag>(); }

}  // namespace runir::tests
