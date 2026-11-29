// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"
#include "planning_fixtures.hpp"

#include <chrono>
#include <gtest/gtest.h>
#include <runir/kr/dl/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/evaluation_storage.hpp>
#include <runir/kr/ps/base/dl/parser.hpp>
#include <runir/kr/ps/base/repository.hpp>
#include <runir/kr/ps/base/sketch_executor.hpp>
#include <runir/kr/task_context.hpp>
#include <runir/kr/uns/classify.hpp>
#include <runir/kr/uns/dl/parser.hpp>
#include <runir/kr/uns/repository.hpp>
#include <tyr/planning/states/state_repository.hpp>

namespace runir::tests
{

namespace
{

template<tyr::TaskKind Kind>
void check_classifier_failures(const datasets::TaskSearchContextPtr<Kind>& search_context)
{
    auto task = search_context->task;
    auto task_context = kr::TaskContext<Kind>::create(kr::DomainContext::create(task->domain()), search_context);

    auto dl_repository = task_context->domain_context->base_repository->template get_ptr<runir::kr::dl::ConstructorRepository>();
    auto repository = task_context->domain_context->base_repository;
    const auto sketch = kr::ps::base::dl::parse_sketch(read_fixture("kr/ps/base/executor/any_transition.sketch"), task->domain().domain(), *repository);

    auto classifier_dl_repository = task_context->domain_context->uns_repository->template get_ptr<runir::kr::dl::ConstructorRepository>();
    auto classifier_repository = task_context->domain_context->uns_repository;
    const auto classifier = kr::uns::dl::parse_classifier(read_fixture("kr/uns/always.classifier"), task->domain().domain(), *classifier_repository);

    auto options = kr::ps::base::SketchSearchOptions<Kind> {};
    options.classifier = classifier;
    const auto result = kr::ps::base::find_solution(task_context, sketch, options);

    EXPECT_EQ(result.status, kr::ps::ProofStatus::FAILURE);
    EXPECT_EQ(result.statistics.num_expanded, 0);
    EXPECT_EQ(result.statistics.num_generated, 0);
    ASSERT_TRUE(result.graph);
    ASSERT_EQ(result.graph->num_vertices(), 1);
    EXPECT_EQ(result.graph->num_edges(), 0);
    ASSERT_EQ(result.deadend_states.size(), 1);
    EXPECT_TRUE(result.open_states.empty());
    const auto& label = result.graph->vertex_value(result.deadend_states.front());
    EXPECT_FALSE(label.is_goal);
    EXPECT_FALSE(label.is_alive);
    EXPECT_TRUE(label.is_unsolvable);
    EXPECT_EQ(task_context->dl_denotation_repository->template size<kr::dl::semantics::Denotation<kr::dl::BooleanTag>>(), 0);

    options.max_time = std::chrono::steady_clock::duration::zero();
    const auto timed_out = kr::ps::base::find_solution(task_context, sketch, options);
    EXPECT_EQ(timed_out.status, kr::ps::ProofStatus::OUT_OF_TIME);
    EXPECT_TRUE(timed_out.deadend_states.empty());
    EXPECT_TRUE(timed_out.open_states.empty());
    ASSERT_TRUE(timed_out.graph);
    ASSERT_EQ(timed_out.graph->num_vertices(), 1);
    EXPECT_TRUE(timed_out.graph->vertex_value(0).is_unsolvable);
    options.max_time.reset();

    const auto goal_classifier = kr::uns::dl::parse_classifier(
        read_fixture("kr/ps/base/executor/base_find_solution_treats_classifier_matches_as_terminal_failures/goal_classifier.classifier"),
        task->domain().domain(),
        *classifier_repository);
    options.universal = true;
    options.classifier = goal_classifier;
    const auto goal_result = kr::ps::base::find_solution(task_context, sketch, options);
    auto found_goal = false;
    auto storage = kr::dl::semantics::EvaluationStorage(*task_context->dl_denotation_repository);
    for (const auto vertex : goal_result.graph->vertices())
    {
        const auto& goal_label = goal_result.graph->vertex_value(vertex);
        if (!goal_label.is_goal)
            continue;
        auto context = kr::dl::semantics::StateEvaluationContext<Kind>(goal_label.state.unpack(), task_context->dl_builder, storage);
        storage.reset_dynamic();
        EXPECT_TRUE(kr::uns::classify<Kind>(goal_classifier, context));
        EXPECT_FALSE(goal_label.is_unsolvable);
        found_goal = true;
    }
    EXPECT_TRUE(found_goal);
}

}  // namespace

TEST(RunirTests, BaseFindSolutionTreatsClassifierMatchesAsTerminalFailures) { check_classifier_failures(make_gripper_ground_context()); }

TEST(RunirTests, BaseLiftedFindSolutionTreatsClassifierMatchesAsTerminalFailures)
{
    check_classifier_failures(
        make_lifted_context(benchmark_path("classical/tests/gripper/domain.pddl"), benchmark_path("classical/tests/gripper/test-1.pddl")));
}

}  // namespace runir::tests
