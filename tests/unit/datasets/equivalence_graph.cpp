// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"
#include "planning_fixtures.hpp"

#include <boost/json.hpp>
#include <filesystem>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <iostream>
#include <memory>
#include <runir/datasets/datasets.hpp>
#include <runir/datasets/equivalence_graph.hpp>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tyr/planning/tasks/ground/task.hpp>
#include <tyr/planning/tasks/lifted/task.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>
#include <yggdrasil/serialization/json_suite.hpp>

namespace runir::tests
{

static_assert(datasets::StateGraphVertexRef(0, 1) == datasets::StateGraphVertexRef(0, 1));
static_assert(datasets::StateGraphVertexRef(0, 1) != datasets::StateGraphVertexRef(0, 2));
static_assert(datasets::StateGraphVertexRef(0, 1) < datasets::StateGraphVertexRef(0, 2));
static_assert(datasets::StateGraphVertexRef(0, 1) <= datasets::StateGraphVertexRef(0, 1));
static_assert(datasets::StateGraphVertexRef(0, 2) > datasets::StateGraphVertexRef(0, 1));
static_assert(datasets::StateGraphVertexRef(0, 2) >= datasets::StateGraphVertexRef(0, 2));

namespace
{

struct EquivalenceGraphFigureCase
{
    std::string name;
    std::filesystem::path domain_file;
    urd::Sequence<std::filesystem::path> task_files;
    datasets::EquivalencePolicyMode equivalence_policy;
    std::size_t expected_num_vertices = 0;
    std::size_t expected_num_edges = 0;
};

auto parse_equivalence_policy_mode(std::string_view value) -> datasets::EquivalencePolicyMode
{
    if (value == "identity")
        return datasets::EquivalencePolicyMode::IDENTITY;
    if (value == "gi")
        return datasets::EquivalencePolicyMode::GI;
    throw std::runtime_error(fmt::format("Unsupported equivalence policy mode: {}", value));
}

EquivalenceGraphFigureCase parse_case(const boost::json::object& object)
{
    auto task_files = urd::Sequence<std::filesystem::path> {};
    for (const auto& task_file : ygg::common::as_array(*object.if_contains("task_files"), "case.task_files"))
        task_files.push_back(benchmark_path(std::string(task_file.as_string())));

    return EquivalenceGraphFigureCase { ygg::common::as_string(object, "name", "case"),
                                        benchmark_path(ygg::common::as_string(object, "domain_file", "case")),
                                        std::move(task_files),
                                        parse_equivalence_policy_mode(ygg::common::as_string(object, "equivalence_policy", "case")),
                                        ygg::common::as_size(object, "expected_num_vertices", "case"),
                                        ygg::common::as_size(object, "expected_num_edges", "case") };
}

urd::Sequence<EquivalenceGraphFigureCase> load_cases()
{
    const auto suite = load_fixture_json("datasets/equivalence_graph.json");
    const auto& suite_object = ygg::common::as_object(suite, "suite");
    const auto* tests_value = suite_object.if_contains("tests");
    if (!tests_value)
        throw std::runtime_error("suite.tests is required.");

    auto result = urd::Sequence<EquivalenceGraphFigureCase> {};
    for (const auto& case_value : ygg::common::as_array(*tests_value, "suite.tests"))
        result.push_back(parse_case(ygg::common::as_object(case_value, "case")));
    return result;
}

class EquivalenceGraphTest : public ::testing::TestWithParam<EquivalenceGraphFigureCase>
{
};

}  // namespace

TEST_P(EquivalenceGraphTest, MatchesExpectedProperties)
{
    const auto& param = GetParam();
    auto contexts = make_ground_contexts(param.domain_file, param.task_files);
    auto options = datasets::EquivalenceGraphGenerationOptions {};
    options.policy_mode = param.equivalence_policy;

    auto colors = std::make_shared<datasets::ColorRepository>(contexts.front()->task->formalism_domain().repository());
    const auto result = datasets::generate_equivalence_graph(contexts, options, *colors);
    const auto figure = fmt::format("{}", *result.graph);

    std::cout << "EQUIVALENCE_GRAPH_FIGURE " << param.name << "\n" << figure;
    EXPECT_EQ(result.graph->num_vertices(), param.expected_num_vertices);
    EXPECT_EQ(result.graph->num_edges(), param.expected_num_edges);
    ASSERT_EQ(result.state_graph_results.size(), param.task_files.size());
    for (const auto& state_graph_result : result.state_graph_results)
    {
        ASSERT_NE(state_graph_result.graph, nullptr);
        EXPECT_GT(state_graph_result.graph->num_vertices(), 0);
    }

    if (param.equivalence_policy == datasets::EquivalencePolicyMode::GI && result.state_graph_results.size() == 1)
    {
        EXPECT_EQ(result.state_graph_results.front().graph->num_vertices(), result.graph->num_vertices());
    }
}

TEST(EquivalenceGraphTest, RetainsStateRepositoriesBeyondTheSearchContexts)
{
    const auto check = []<tyr::TaskKind Kind>(datasets::TaskSearchContextPtr<Kind> context)
    {
        const auto repository = std::weak_ptr(context->state_repository);
        auto result = datasets::EquivalenceGraphConstructionResult<Kind> {};
        {
            auto colors = datasets::ColorRepository(context->task->formalism_domain().repository());
            auto contexts = datasets::TaskSearchContextList<Kind> { std::move(context) };
            result = datasets::generate_equivalence_graph(contexts, datasets::EquivalenceGraphGenerationOptions {}, colors);
        }
        ASSERT_FALSE(repository.expired());
        ASSERT_EQ(result.state_graph_results.size(), 1);
        EXPECT_EQ(result.state_graph_results.front().state_repository, repository.lock());
    };
    const auto root = benchmark_path("classical/tests/gripper");
    check(make_gripper_ground_context());
    check(make_lifted_context(root / "domain.pddl", root / "test-1.pddl"));
}

TEST(EquivalenceGraphTest, RejectsUnsupportedPolicyMode)
{
    const auto root = benchmark_path("classical/tests/gripper");
    auto contexts = make_ground_contexts(root / "domain.pddl", { root / "test-1.pddl" });
    auto colors = std::make_shared<datasets::ColorRepository>(contexts.front()->task->formalism_domain().repository());
    auto options = datasets::EquivalenceGraphGenerationOptions {};
    options.policy_mode = static_cast<datasets::EquivalencePolicyMode>(255);

    EXPECT_THROW(
        try { static_cast<void>(datasets::generate_equivalence_graph(contexts, options, *colors)); } catch (const std::runtime_error& error) {
            EXPECT_STREQ(error.what(), "Unsupported equivalence policy mode: 255.");
            throw;
        },
        std::runtime_error);
}

TEST(EquivalenceGraphTest, RejectsCrossGraphConcreteStateEdge)
{
    const auto root = benchmark_path("classical/tests/gripper");
    auto contexts = make_ground_contexts(root / "domain.pddl", { root / "test-1.pddl", root / "test-1.pddl" });
    auto options = datasets::EquivalenceGraphGenerationOptions {};
    options.policy_mode = datasets::EquivalencePolicyMode::GI;
    auto colors = std::make_shared<datasets::ColorRepository>(contexts.front()->task->formalism_domain().repository());

    EXPECT_THROW(
        try { static_cast<void>(datasets::generate_equivalence_graph(contexts, options, *colors)); } catch (const std::runtime_error& error) {
            EXPECT_STREQ(error.what(), "Cannot create a concrete state edge to a representative in a different state graph.");
            throw;
        },
        std::runtime_error);
}

TEST(EquivalenceGraphTest, ReusesColorsAcrossProblems)
{
    const auto root = benchmark_path("classical/tests/gripper");
    auto contexts = make_ground_contexts(root / "domain.pddl", { root / "test-1.pddl", root / "test-1.pddl" });
    auto colors = std::make_shared<datasets::ColorRepository>(contexts.front()->task->formalism_domain().repository());
    auto num_colors = std::size_t { 0 };

    for (std::size_t iteration = 0; iteration < contexts.size(); ++iteration)
    {
        auto problem_contexts = datasets::TaskSearchContextList<tyr::GroundTag> { contexts[iteration] };
        auto options = datasets::EquivalenceGraphGenerationOptions {};
        options.policy_mode = datasets::EquivalencePolicyMode::GI;
        const auto result = datasets::generate_equivalence_graph(problem_contexts, options, *colors);

        EXPECT_EQ(result.graph->num_vertices(), 18);
        EXPECT_EQ(result.graph->num_edges(), 60);
        if (iteration == 0)
            num_colors = colors->size<datasets::Color>();
        else
            EXPECT_EQ(colors->size<datasets::Color>(), num_colors);
    }

    EXPECT_GT(num_colors, 0);
}

INSTANTIATE_TEST_SUITE_P(RunirDatasets,
                         EquivalenceGraphTest,
                         ::testing::ValuesIn(load_cases()),
                         [](const testing::TestParamInfo<EquivalenceGraphFigureCase>& param_info) { return param_info.param.name; });

}  // namespace runir::tests
