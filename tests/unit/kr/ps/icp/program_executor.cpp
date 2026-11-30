// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"
#include "planning_fixtures.hpp"
#include "record_copy.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <gtest/gtest.h>
#include <runir/datasets/successors.hpp>
#include <runir/kr/database/syntax/query_repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/ps/icp/detail/rule_evaluation/context.hpp>
#include <runir/kr/ps/icp/dl/parser.hpp>
#include <runir/kr/ps/icp/program_executor.hpp>
#include <runir/kr/ps/icp/successor_expander.hpp>
#include <runir/kr/task_context.hpp>
#include <tyr/planning/successors/ground/successor_generator.hpp>
#include <tyr/planning/successors/lifted/successor_generator.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::tests
{

namespace
{

using Status = kr::ps::ProofStatus;
using Outcome = kr::ps::ProgramOutcome;

std::string rule(const std::string& name, const std::string& source, const std::string& target, const std::string& body)
{ return "(:rule (:symbol " + name + ") (:expression (:source-memory " + source + ") (:target-memory " + target + ") " + body + "))"; }

std::string load(const std::string& feature, const std::string& reg = "r0", const std::string& effects = "")
{ return "(:load (:conditions) (:concept " + feature + ") (:register (:concept " + reg + ")) (:effects " + effects + "))"; }

std::string move(const std::string& target)
{
    return R"((:crule (:action "move") (:arguments from to) (:conditions)
        (:xconditions (belongs (:argument to) (:concept )"
           + target + R"()))
        (:xeffects) (:effects (unchanged Count))))";
}

std::string module(const std::string& rules, const std::string& resets = "")
{
    return R"((:module (:symbol policy) (:arguments) (:registers (:concept r0) (:concept r1))
        (:entry m0) (:memory m0 m1 m2 m3 m4 m5 m6)
        (:features
            (:concept (:symbol Candidates) (:expression (c_atomic_state "candidate")))
            (:concept (:symbol Good) (:expression (c_and (c_atomic_state "candidate") (c_not (c_atomic_state "bad")))))
            (:concept (:symbol Empty) (:expression (c_bot)))
            (:concept (:symbol Here) (:expression (c_atomic_state "at")))
            (:concept (:symbol Goal) (:expression (c_atomic_goal "at" true)))
            (:concept (:symbol R) (:expression (c_register r0)))
            (:concept (:symbol R1) (:expression (c_register r1)))
            (:concept (:symbol Reset) (:expression (c_and (c_register r1) (c_atomic_state "at"))))
            (:concept (:symbol Together) (:expression (c_and (c_register r0) (c_register r1))))
            (:numerical (:symbol Count) (:expression (n_count (c_atomic_state "at"))))
            (:boolean (:symbol Bad) (:expression (b_nonempty (c_and (c_register r0) (c_atomic_state "bad"))))))
        (:rules )"
           + rules + ") (:reset-spo " + resets + "))";
}

template<tyr::TaskKind Kind>
auto make_context(const std::string& fixture)
{
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/ps/ext" / fixture;
    auto search = [&]()
    {
        if constexpr (std::same_as<Kind, tyr::GroundTag>)
            return make_ground_context(directory / "domain.pddl", directory / "task.pddl");
        else
            return make_lifted_context(directory / "domain.pddl", directory / "task.pddl");
    }();
    return kr::TaskContext<Kind>::create(kr::DomainContext::create(search->task->domain()), search);
}

template<tyr::TaskKind Kind>
auto program(const kr::TaskContextPtr<Kind>& context, const std::string& text)
{
    return kr::ps::icp::dl::parse_program("(:program (:entry policy) " + text + ")",
                                          context->search_context->task->domain().domain(),
                                          *context->domain_context->icp_repository);
}

template<tyr::TaskKind Kind, kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy>
auto initial(kr::ps::icp::SuccessorExpander<Kind, EvaluationPolicy>& expander)
{
    auto& search = *expander.get_task_context()->search_context;
    const auto node = runir::datasets::initial_node(search);
    const tyr::planning::StateBuilderView<Kind>& state = node.state();  // read as the borrowed view
    return expander.initial_state(state);
}

template<tyr::TaskKind Kind, kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy>
auto successors(kr::ps::icp::SuccessorExpander<Kind, EvaluationPolicy>& expander, kr::ps::icp::ProgramStateView<Kind> source, bool grouped = false)
{
    auto result = urd::Store<urd::sequence<typename kr::ps::icp::SuccessorExpander<Kind, EvaluationPolicy>::Step>> {};
    auto stats = kr::ps::icp::ProgramSearchStatistics {};
    expander.for_each_successor(
        source,
        stats,
        [&](const auto& step)
        {
            result.push_back(step);
            return true;
        },
        [] { return false; },
        grouped);
    return result;
}

template<tyr::TaskKind Kind>
void check_evaluation_policies()
{
    auto context = make_context<Kind>("choose");
    const auto policy = program(context,
                                module(rule("load-bad", "m0", "m1", load("Candidates", "r0", "(positive Bad)"))
                                       + rule("load-good", "m0", "m1", load("Candidates", "r0", "(negative Bad)")) + rule("move", "m1", "m2", move("R"))
                                       + rule("finish", "m2", "m3", move("Goal"))));
    auto full = kr::ps::icp::SuccessorExpander<Kind, kr::dl::semantics::FullEvaluationPolicy<Kind>>(context, policy);
    auto delta = kr::ps::icp::SuccessorExpander<Kind, kr::dl::semantics::DeltaEvaluationPolicy<Kind>>(context, policy);
    const auto source = initial(full);
    EXPECT_EQ(initial(delta), source);

    for (const auto grouped : { false, true })
    {
        SCOPED_TRACE(grouped);
        const auto compare = [&](kr::ps::icp::ProgramStateView<Kind> state)
        {
            auto expected = successors(full, state, grouped);
            const auto actual = successors(delta, state, grouped);
            EXPECT_EQ(actual.size(), expected.size());
            for (size_t i = 0; i < std::min(actual.size(), expected.size()); ++i)
            {
                EXPECT_EQ(actual[i].status, expected[i].status);
                EXPECT_EQ(actual[i].target, expected[i].target);
                EXPECT_EQ(actual[i].rule, expected[i].rule);
                EXPECT_EQ(actual[i].planning_successor.has_value(), expected[i].planning_successor.has_value());
                if (actual[i].planning_successor && expected[i].planning_successor)
                {
                    EXPECT_EQ(actual[i].planning_successor->label(), expected[i].planning_successor->label());
                }
            }
            return expected;
        };
        const auto loaded = compare(source);
        ASSERT_EQ(loaded.size(), 2);
        EXPECT_NE(loaded.front().target.registers(), loaded.back().target.registers());
        auto finishes = 0;
        for (const auto& step : loaded)
        {
            ASSERT_EQ(step.status, Outcome::APPLIED);
            EXPECT_EQ(step.target.state(), source.state());
            EXPECT_NE(step.target.registers(), source.registers());
            const auto moved = compare(step.target);
            ASSERT_EQ(moved.size(), 1);
            ASSERT_EQ(moved.front().status, Outcome::APPLIED);
            EXPECT_NE(moved.front().target.state(), source.state());
            const auto finished = compare(moved.front().target);
            ASSERT_EQ(finished.size(), 1);
            finishes += finished.front().status == Outcome::APPLIED;
            compare(step.target);
            compare(source);
        }
        EXPECT_EQ(finishes, 1);
    }
}

template<tyr::TaskKind Kind>
void check_executor()
{
    auto context = make_context<Kind>("choose");
    auto options = kr::ps::icp::ProgramSearchOptions<Kind> {};
    const auto tail = rule("move", "m1", "m2", move("R")) + rule("finish", "m2", "m3", move("Goal"));
    const auto filtered = program(context, module(rule("select", "m0", "m1", load("Candidates", "r0", "(negative Bad)")) + tail));
    for (const auto universal : { false, true })
    {
        options.universal = universal;
        const auto result = kr::ps::icp::find_solution(context, filtered, options);
        ASSERT_EQ(result.status, Status::SUCCESS);
        EXPECT_TRUE(result.cycle.empty());
        EXPECT_EQ(result.plan.has_value(), !universal);
        if (result.plan)
        {
            EXPECT_EQ(result.plan->length(), 2);
        }
    }

    // First load binding is the bad object; universal execution retains the other branch through the goal.
    const auto branching = program(context, module(rule("select", "m0", "m1", load("Candidates")) + tail));
    options.universal = false;
    const auto greedy = kr::ps::icp::find_solution(context, branching, options);
    EXPECT_EQ(greedy.status, Status::FAILURE);
    EXPECT_FALSE(greedy.plan);
    EXPECT_EQ(greedy.graph->out_degree(0), 1);
    options.universal = true;
    const auto complete = kr::ps::icp::find_solution(context, branching, options);
    EXPECT_EQ(complete.status, Status::FAILURE);
    EXPECT_EQ(complete.graph->out_degree(0), 2);
    auto goals = 0U;
    auto non_goals = 0U;
    for (const auto vertex : complete.graph->vertices())
    {
        const auto goal = complete.graph->vertex_value(vertex).is_goal;
        goals += goal;
        non_goals += !goal;
    }

    EXPECT_EQ(goals, 1);
    EXPECT_EQ(complete.statistics.num_expanded, non_goals);

    const auto good_path = rule("move", "m0", "m1", move("Good")) + rule("finish", "m1", "m2", move("Goal"));
    const auto empty = program(context, module(rule("empty", "m0", "m1", load("Empty")) + good_path));
    options.universal = false;
    EXPECT_EQ(kr::ps::icp::find_solution(context, empty, options).status, Status::FAILURE);
    options.universal = true;
    const auto empty_result = kr::ps::icp::find_solution(context, empty, options);
    EXPECT_EQ(empty_result.status, Status::FAILURE);
    EXPECT_FALSE(empty_result.deadend_states.empty());
    EXPECT_EQ(empty_result.graph->num_edges(), 2);

    const auto cycle_program = program(context,
                                       module(rule("select", "m0", "m1", load("Here")) + rule("repeat", "m1", "m1", load("Here"))
                                              + rule("move", "m1", "m2", move("Good")) + rule("finish", "m2", "m3", move("Goal"))));
    const auto cycle = kr::ps::icp::find_solution(context, cycle_program, options);
    EXPECT_EQ(cycle.status, Status::FAILURE);
    EXPECT_FALSE(cycle.cycle.empty());
    goals = 0;
    for (const auto vertex : cycle.graph->vertices())
        goals += cycle.graph->vertex_value(vertex).is_goal;
    EXPECT_EQ(goals, 1);

    // Parallel rules share their target configuration and its expansion, while preserving both labeled edges.
    const auto parallel =
        program(context,
                module(rule("first", "m0", "m1", move("Good")) + rule("parallel", "m0", "m1", move("Good")) + rule("finish", "m1", "m2", move("Goal"))));
    const auto joined = kr::ps::icp::find_solution(context, parallel, options);
    EXPECT_EQ(joined.status, Status::SUCCESS);
    EXPECT_EQ(joined.graph->num_vertices(), 3);
    EXPECT_EQ(joined.graph->num_edges(), 3);
    EXPECT_EQ(joined.statistics.num_expanded, 2);

    const auto unset = program(context, module(rule("unset", "m0", "m1", R"((:crule (:action "move") (:arguments from to)
        (:conditions) (:xconditions (not-belongs (:register (:concept r0)) (:concept Empty))) (:xeffects)))")));
    const auto unset_result = kr::ps::icp::find_solution(context, unset, options);
    EXPECT_EQ(unset_result.status, Status::FAILURE);
    EXPECT_EQ(unset_result.graph->num_edges(), 0);

    options.max_num_states = 0;
    EXPECT_EQ(kr::ps::icp::find_solution(context, filtered, options).status, Status::OUT_OF_STATES);
    options.max_num_states = 100;
    options.max_time = std::chrono::steady_clock::duration::zero();
    EXPECT_EQ(kr::ps::icp::find_solution(context, filtered, options).status, Status::OUT_OF_TIME);
}

template<tyr::TaskKind Kind>
void check_histories()
{
    auto context = make_context<Kind>("choose");
    const auto role_policy = program(context, R"((:module (:symbol policy) (:arguments) (:registers (:role edge))
        (:entry m0) (:memory m0 m1)
        (:features (:role (:symbol Edges) (:expression (r_atomic_state "edge")))
                   (:numerical (:symbol Bound) (:expression (n_count (r_register edge)))))
        (:rules (:rule (:symbol load-edge) (:expression (:source-memory m0) (:target-memory m1)
            (:load (:conditions) (:role Edges) (:register (:role edge)) (:effects (increases Bound))))))
        (:reset-spo)))");
    auto role_expander = kr::ps::icp::SuccessorExpander<Kind>(context, role_policy);
    const auto role_initial = initial(role_expander);
    const auto role_steps = successors(role_expander, role_initial);
    ASSERT_EQ(role_steps.size(), 3);
    for (const auto& step : role_steps)
    {
        EXPECT_EQ(step.status, Outcome::APPLIED);
        EXPECT_EQ(step.target.state(), role_initial.state());
        EXPECT_NE(step.target.registers(), role_initial.registers());
    }

    const auto prefix = rule("load-good", "m0", "m1", load("Good")) + rule("load-start", "m1", "m2", load("Here"));
    const auto policy = program(context, module(prefix + rule("reload-good", "m2", "m3", load("Good"))));
    auto expander = kr::ps::icp::SuccessorExpander<Kind>(context, policy);
    const auto source = initial(expander);
    for (const auto history : source.histories().concepts())
        EXPECT_EQ(history.value().count(), 0);
    const auto step1 = successors(expander, source);
    ASSERT_EQ(step1.size(), 1);
    ASSERT_EQ(step1.front().status, Outcome::APPLIED);
    const auto step2 = successors(expander, step1.front().target);
    ASSERT_EQ(step2.size(), 1);
    ASSERT_EQ(step2.front().status, Outcome::APPLIED);
    const auto repeated = successors(expander, step2.front().target);
    ASSERT_EQ(repeated.size(), 1);
    EXPECT_EQ(repeated.front().status, Outcome::NO_APPLICABLE_ACTION);
    EXPECT_EQ(source.state(), step2.front().target.state());

    // Equal planning state, memory, and registers with different histories must have distinct identities.
    const auto cleared_view = step2.front().target;
    auto cleared = runir::tests::copy_fields(*cleared_view.context()[cleared_view.index()]);
    cleared.histories = source.histories().index();
    const auto unvisited = context->icp_execution_repository->insert(cleared).first;
    EXPECT_NE(unvisited, step2.front().target);
    const auto allowed = successors(expander, unvisited);
    ASSERT_EQ(allowed.size(), 1);
    EXPECT_EQ(allowed.front().status, Outcome::APPLIED);

    const auto reset_policy =
        program(context, module(prefix + rule("reset", "m2", "m3", load("Here", "r1")) + rule("reload-good", "m3", "m4", load("Good")), "(:prec R R1)"));
    auto reset_expander = kr::ps::icp::SuccessorExpander<Kind>(context, reset_policy);
    auto current = initial(reset_expander);
    for (int i = 0; i < 4; ++i)
    {
        const auto next = successors(reset_expander, current);
        ASSERT_EQ(next.size(), 1);
        ASSERT_EQ(next.front().status, Outcome::APPLIED) << i;
        current = next.front().target;
    }

    EXPECT_EQ(current.memory_state().name(), "m4");

    // A reset concept losing its last member also clears predecessor histories.
    const auto exit_policy = program(context,
                                     module(rule("reset-start", "m0", "m1", load("Here", "r1")) + rule("load-good", "m1", "m2", load("Good"))
                                                + rule("load-start", "m2", "m3", load("Here")) + rule("reset-exit", "m3", "m4", load("Good", "r1"))
                                                + rule("reload-good", "m4", "m5", load("Good")),
                                            "(:prec R Reset)"));
    auto exit_expander = kr::ps::icp::SuccessorExpander<Kind>(context, exit_policy);
    current = initial(exit_expander);
    for (int i = 0; i < 5; ++i)
    {
        const auto next = successors(exit_expander, current);
        ASSERT_EQ(next.size(), 1);
        ASSERT_EQ(next.front().status, Outcome::APPLIED) << i;
        current = next.front().target;
    }

    EXPECT_EQ(current.memory_state().name(), "m5");

    // Re-entry is checked against the source history even if this very transition would reset it.
    const auto same_step = program(
        context,
        module(prefix + rule("prepare-reset", "m2", "m3", load("Good", "r1")) + rule("reenter-and-reset", "m3", "m4", load("Good")), "(:prec R Together)"));
    auto same_expander = kr::ps::icp::SuccessorExpander<Kind>(context, same_step);
    current = initial(same_expander);
    for (int i = 0; i < 3; ++i)
    {
        const auto next = successors(same_expander, current);
        ASSERT_EQ(next.size(), 1);
        ASSERT_EQ(next.front().status, Outcome::APPLIED) << i;
        current = next.front().target;
    }
    const auto same_result = successors(same_expander, current);
    ASSERT_EQ(same_result.size(), 1);
    EXPECT_EQ(same_result.front().status, Outcome::NO_APPLICABLE_ACTION);
}

template<tyr::TaskKind Kind>
void check_normalized_arguments()
{
    auto context = make_context<Kind>("action_existential");
    const auto make = [&](const std::string& column)
    {
        return program(context,
                       R"((:module (:symbol policy) (:arguments) (:registers) (:entry m0) (:memory m0 m1)
            (:features (:concept (:symbol Progress) (:expression (c_project )"
                           + column + R"( (q_join
                (q_atomic_state "done" ()) (q_atomic_state "supports" (X W)))))))
            (:rules )" + rule("finish", "m0", "m1", R"((:crule (:action "finish") (:arguments x) (:conditions) (:xconditions) (:xeffects)))")
                           + ") (:reset-spo))");
    };
    for (const auto universal : { false, true })
    {
        auto options = kr::ps::icp::ProgramSearchOptions<Kind> {};
        options.universal = universal;
        EXPECT_EQ(kr::ps::icp::find_solution(context, make("W"), options).status, Status::FAILURE);
        const auto progress = kr::ps::icp::find_solution(context, make("X"), options);
        EXPECT_EQ(progress.status, Status::SUCCESS);
        if (!universal)
        {
            ASSERT_TRUE(progress.plan);
            EXPECT_EQ(progress.plan.value().length(), 1);
        }
    }
}

template<tyr::TaskKind Kind>
void check_rejected_bindings_stay_unpublished()
{
    for (const auto scenario : { 0, 1, 2, 3 })
    {
        SCOPED_TRACE(scenario);
        auto context = make_context<Kind>("choose");
        auto body = move(scenario == 0 ? "Empty" : "Candidates");
        if (scenario == 1)
            body.replace(body.find("unchanged Count"), std::string("unchanged Count").size(), "increases Count");
        if (scenario == 3)
            body.replace(body.find("(:conditions)"), std::string("(:conditions)").size(), "(:conditions (equal_zero Count))");
        auto source = module(rule("reject", "m0", "m1", body));
        if (scenario == 2)
            source = R"((:module (:symbol policy) (:arguments) (:registers) (:entry m0) (:memory m0 m1)
                (:features (:concept (:symbol Candidates) (:expression (c_atomic_state "candidate"))))
                (:rules )"
                     + rule("reject", "m0", "m1", R"((:crule (:action "move") (:arguments from to) (:conditions) (:xconditions) (:xeffects)))")
                     + ") (:reset-spo))";
        const auto rejected = program(context, source);
        auto expander = kr::ps::icp::SuccessorExpander<Kind>(context, rejected);
        const auto state = initial(expander);
        const auto count_bindings = [&]
        {
            size_t count = 0;
            for (const auto action : context->search_context->task->task().domain().actions())
                count += context->search_context->task->repository()->template size<ygg::Row<tyr::formalism::ActionVariant<tyr::LiftedTag>>>(action.index());
            return count;
        };
        const auto before = count_bindings();
        const auto rejected_steps = successors(expander, state);
        ASSERT_EQ(rejected_steps.size(), 1);
        EXPECT_EQ(rejected_steps.front().status, Outcome::NO_APPLICABLE_ACTION);
        EXPECT_EQ(count_bindings(), before);

        const auto admitted = program(context, module(rule("accept", "m0", "m1", move("Candidates"))));
        auto accepted_expander = kr::ps::icp::SuccessorExpander<Kind>(context, admitted);
        const auto accepted_state = initial(accepted_expander);
        const auto accepted_steps = successors(accepted_expander, accepted_state);
        ASSERT_EQ(accepted_steps.size(), 2);
        EXPECT_EQ(count_bindings(), before + (std::same_as<Kind, tyr::LiftedTag> ? 2 : 0));
        // Direct matching also checks conditions, argument filters, and memory before effects.
        // Scenario 2 passes the rule itself and is rejected separately by history admission.
        ASSERT_TRUE(accepted_steps.front().planning_successor);
        const auto candidate = runir::datasets::unpacked(accepted_steps.front().planning_successor.value());
        auto workspace = kr::ps::icp::detail::RuleEvaluationWorkspace<Kind>(context, rejected);
        auto evaluation_context = kr::ps::RuleEvaluationContext<kr::IcpFamilyTag, Kind> { &workspace, state.state() };
        const auto published_before_matching = count_bindings();
        for (const auto rules : rejected.entry_mod().memory_transitions())
            for (const auto variant : rules)
                std::visit(
                    [&]<kr::ps::icp::RuleKind Tag>(kr::ps::icp::RuleView<Tag> concrete)
                    {
                        if constexpr (std::same_as<Tag, kr::ps::icp::CruleTag>)
                        {
                            const auto evaluator = kr::ps::icp::detail::RuleEvaluator<Kind, Tag>(*context, concrete, variant);
                            EXPECT_EQ(evaluator.matches(evaluation_context, state, candidate), scenario == 2);
                            EXPECT_FALSE(evaluator.matches(evaluation_context, accepted_steps.front().target, candidate));
                        }
                        else
                            ADD_FAILURE() << "Expected a crule";
                    },
                    variant.variant());
        EXPECT_EQ(count_bindings(), published_before_matching);
        const auto repeated = successors(accepted_expander, accepted_state);
        ASSERT_EQ(repeated.size(), accepted_steps.size());
        for (size_t i = 0; i < accepted_steps.size(); ++i)
        {
            ASSERT_TRUE(accepted_steps[i].planning_successor);
            EXPECT_EQ(accepted_steps[i].planning_successor.value().label(), repeated[i].planning_successor.value().label());
            EXPECT_EQ(runir::datasets::label_binding(accepted_steps[i].planning_successor.value().label()).template resolve<tyr::formalism::Object>().size(),
                      2);
        }
    }
}

template<tyr::TaskKind Kind>
void check_load_evaluator_entry_checks()
{
    for (const auto scenario : { 0, 1, 2, 3, 4 })
    {
        SCOPED_TRACE(scenario);
        auto task = make_context<Kind>("choose");
        auto body = load(scenario == 2 || scenario == 4 ? "Empty" : "Candidates");
        if (scenario == 0)
            body.replace(body.find("(:conditions)"), std::string("(:conditions)").size(), "(:conditions (equal_zero Count))");
        const auto policy = program(task, module(rule("load", scenario == 1 ? "m1" : "m0", "m2", body)));
        auto workspace = kr::ps::icp::detail::RuleEvaluationWorkspace<Kind>(task, policy);
        auto& search = *task->search_context;
        const auto node = runir::datasets::initial_node(search);
        const tyr::planning::StateBuilderView<Kind>& planning_state = node.state();  // read as the borrowed view
        const auto source = workspace.initial_state(planning_state);
        auto context = kr::ps::RuleEvaluationContext<kr::IcpFamilyTag, Kind> { &workspace, node.state() };
        const auto states_before = task->icp_execution_repository->template size<kr::ps::icp::ProgramState<Kind>>();
        const auto histories_before = task->icp_control_repository->template size<kr::ps::icp::Histories>();
        const auto registers_before = task->dl_denotation_repository->template size<kr::dl::semantics::RegisterValues>();
        auto steps = urd::Store<urd::sequence<kr::ps::ProgramStep<kr::IcpFamilyTag, Kind>>> {};
        for (const auto rules : policy.entry_mod().memory_transitions())
            for (const auto variant : rules)
                std::visit(
                    [&]<kr::ps::icp::RuleKind Tag>(kr::ps::icp::RuleView<Tag> concrete)
                    {
                        if constexpr (std::same_as<Tag, kr::ps::icp::LoadTag<kr::dl::ConceptTag>>)
                        {
                            const auto evaluator = kr::ps::icp::detail::RuleEvaluator<Kind, Tag>(*task, concrete, variant);
                            EXPECT_EQ(evaluator.emit(
                                          context,
                                          source,
                                          [&](auto step)
                                          {
                                              steps.push_back(std::move(step));
                                              return true;
                                          },
                                          [&] { return scenario == 2; }),
                                      scenario != 2);
                        }
                        else
                            ADD_FAILURE() << "Expected a concept load rule";
                    },
                    variant.variant());
        if (scenario == 3)
        {
            ASSERT_EQ(steps.size(), 2);
            for (const auto& step : steps)
                EXPECT_EQ(step.status, Outcome::APPLIED);
        }
        else
        {
            if (scenario == 4)
            {
                ASSERT_EQ(steps.size(), 1);
                EXPECT_EQ(steps.front().status, Outcome::FAILURE);
                EXPECT_EQ(steps.front().target, source);
            }
            else
                EXPECT_TRUE(steps.empty());
            EXPECT_EQ(task->icp_execution_repository->template size<kr::ps::icp::ProgramState<Kind>>(), states_before);
            EXPECT_EQ(task->icp_control_repository->template size<kr::ps::icp::Histories>(), histories_before);
            EXPECT_EQ(task->dl_denotation_repository->template size<kr::dl::semantics::RegisterValues>(), registers_before);
        }
    }
}

template<tyr::TaskKind Kind>
void check_rule_evaluator_scheduling()
{
    auto context = make_context<Kind>("choose");
    const auto policy = program(context, module(rule("first", "m0", "m1", move("Candidates")) + rule("second", "m0", "m2", move("Candidates"))));
    auto expander = kr::ps::icp::SuccessorExpander<Kind>(context, policy);
    const auto source = initial(expander);
    const auto natural = successors(expander, source);
    ASSERT_EQ(natural.size(), 4);
    EXPECT_EQ(natural[0].rule, natural[1].rule);
    EXPECT_EQ(natural[2].rule, natural[3].rule);
    EXPECT_NE(natural[0].rule, natural[2].rule);

    auto history_buffer = [&]
    {
        auto histories = kr::ps::icp::checkout<kr::ps::icp::Histories>(context->icp_control_builder);
        return histories->concepts.data();
    };
    const auto* reused_history_buffer = history_buffer();
    ASSERT_NE(reused_history_buffer, nullptr);

    {
        auto data = urd::data<kr::ps::icp::Histories>();
        const auto source_histories = source.histories();
        data.concepts = source_histories.context()[source_histories.index()]->concepts;
        ASSERT_FALSE(data.concepts.empty());
        data.concepts.push_back(data.concepts.front());
        const auto* buffer = data.concepts.data();
        const auto expected_size = data.concepts.size();
        const auto [stored, created] = context->icp_control_repository->insert(data);
        EXPECT_TRUE(created);
        EXPECT_EQ(stored.context()[stored.index()]->concepts, data.concepts);
        EXPECT_EQ(data.concepts.size(), expected_size);
        EXPECT_EQ(data.concepts.data(), buffer);
        EXPECT_FALSE(context->icp_control_repository->insert(data).second);
    }

    // Repeated grouped expansions retain action-group and history scratch, while the
    // public order remains binding-major and each rule still emits its own edge.
    for (int repetition = 0; repetition < 3; ++repetition)
    {
        auto grouped = urd::Store<urd::sequence<typename kr::ps::icp::SuccessorExpander<Kind>::Step>> {};
        auto statistics = kr::ps::icp::ProgramSearchStatistics {};
        EXPECT_TRUE(expander.for_each_successor(
            source,
            statistics,
            [&](auto step)
            {
                grouped.push_back(std::move(step));
                return true;
            },
            [] { return false; },
            true));
        ASSERT_EQ(grouped.size(), 4);
        EXPECT_EQ(statistics.num_generated, 4);
        EXPECT_EQ(grouped[0].rule, natural[0].rule);
        EXPECT_EQ(grouped[1].rule, natural[2].rule);
        EXPECT_EQ(grouped[2].rule, natural[0].rule);
        EXPECT_EQ(grouped[3].rule, natural[2].rule);
        EXPECT_EQ(grouped[0].target.state(), grouped[1].target.state());
        EXPECT_EQ(grouped[0].target.histories(), grouped[1].target.histories());
        EXPECT_EQ(grouped[2].target.state(), grouped[3].target.state());
        EXPECT_EQ(grouped[2].target.histories(), grouped[3].target.histories());
        EXPECT_EQ(history_buffer(), reused_history_buffer);

        auto accepted = 0;
        statistics = {};
        EXPECT_FALSE(expander.for_each_successor(
            source,
            statistics,
            [&](const auto&)
            {
                ++accepted;
                return false;
            },
            [] { return false; },
            false));
        EXPECT_EQ(accepted, 1);
        EXPECT_EQ(statistics.num_generated, 1);
    }

    // Repeated occurrences keep module order in both natural and grouped expansion.
    auto& repository = *context->domain_context->icp_repository;
    const auto module_data_view = policy.entry_mod();
    auto module_data = runir::tests::copy_fields(*module_data_view.context()[module_data_view.index()]);
    module_data.memory_transitions.clear();
    for (const auto row : { 1, 0, 1 })
        module_data.memory_transitions.push_back(module_data_view.context()[module_data_view.index()]->memory_transitions[row]);
    auto program_data = runir::tests::copy_fields(*policy.context()[policy.index()]);
    program_data.entry_mod = repository.insert(module_data).first.index();
    const auto repeated_policy = repository.insert(program_data).first;
    auto repeated_expander = kr::ps::icp::SuccessorExpander<Kind>(context, repeated_policy);
    const auto repeated_source = initial(repeated_expander);
    const auto expected = std::array { natural[2].rule, natural[0].rule, natural[2].rule };
    for (const auto grouped : { false, true })
    {
        auto steps = urd::Store<urd::sequence<typename kr::ps::icp::SuccessorExpander<Kind>::Step>> {};
        auto statistics = kr::ps::icp::ProgramSearchStatistics {};
        EXPECT_TRUE(repeated_expander.for_each_successor(
            repeated_source,
            statistics,
            [&](auto step)
            {
                steps.push_back(std::move(step));
                return true;
            },
            [] { return false; },
            grouped));
        ASSERT_EQ(steps.size(), 6);
        for (size_t i = 0; i < steps.size(); ++i)
            EXPECT_EQ(steps[i].rule, expected[grouped ? i % 3 : i / 2]);
    }
}

}  // namespace

TEST(RunirTests, IcpGroundEvaluationPoliciesAgreeAfterBacktracking) { check_evaluation_policies<tyr::GroundTag>(); }

TEST(RunirTests, IcpLiftedEvaluationPoliciesAgreeAfterBacktracking) { check_evaluation_policies<tyr::LiftedTag>(); }

TEST(RunirTests, IcpGroundExecution)
{
    check_executor<tyr::GroundTag>();
    check_histories<tyr::GroundTag>();
    check_normalized_arguments<tyr::GroundTag>();
    check_rejected_bindings_stay_unpublished<tyr::GroundTag>();
    check_rule_evaluator_scheduling<tyr::GroundTag>();
    check_load_evaluator_entry_checks<tyr::GroundTag>();
}

TEST(RunirTests, IcpLiftedExecution)
{
    check_executor<tyr::LiftedTag>();
    check_histories<tyr::LiftedTag>();
    check_normalized_arguments<tyr::LiftedTag>();
    check_rejected_bindings_stay_unpublished<tyr::LiftedTag>();
    check_rule_evaluator_scheduling<tyr::LiftedTag>();
    check_load_evaluator_entry_checks<tyr::LiftedTag>();
}

}  // namespace runir::tests
