// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "planning_fixtures.hpp"

#include <gtest/gtest.h>
#include <limits>
#include <memory>
#include <runir/datasets/state_graph.hpp>
#include <stdexcept>
#include <tuple>
#include <tyr/planning/states/state_builder.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/successors/successor_generator.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::tests
{

namespace
{
}  // namespace

TEST(StateGraphTest, AnnotatesGeneratedGraphWithReachabilityAndGoalMetadata)
{
    auto context = make_gripper_ground_context();
    const auto graph = datasets::generate_state_graph(*context);
    const auto annotated = datasets::annotate_state_graph(*context, *graph, datasets::StateGraphCostMode::UNIT_COST);
    const auto& forward_graph = *annotated;

    ASSERT_GT(forward_graph.num_vertices(), 0);

    auto num_initial = std::size_t { 0 };
    auto num_goal = std::size_t { 0 };
    auto num_alive = std::size_t { 0 };
    for (auto vertex : forward_graph.vertices())
    {
        const auto& label = forward_graph.vertex_value(vertex);
        if (label.is_initial)
        {
            ++num_initial;
            EXPECT_TRUE(label.is_alive);
            EXPECT_FALSE(label.is_unsolvable);
        }
        if (label.is_goal)
        {
            ++num_goal;
            EXPECT_EQ(label.goal_distance, 0);
            EXPECT_TRUE(label.is_alive);
            EXPECT_FALSE(label.is_unsolvable);
        }
        if (label.is_alive)
        {
            ++num_alive;
            EXPECT_FALSE(label.is_unsolvable);
            EXPECT_LT(label.goal_distance, std::numeric_limits<ygg::float_t>::infinity());
        }
        else
        {
            EXPECT_TRUE(label.is_unsolvable);
            EXPECT_EQ(label.goal_distance, std::numeric_limits<ygg::float_t>::infinity());
        }
    }

    EXPECT_EQ(num_initial, 1);
    EXPECT_GT(num_goal, 0);
    EXPECT_GT(num_alive, 0);
}

}  // namespace runir::tests
