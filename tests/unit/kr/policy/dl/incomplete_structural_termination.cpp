// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"

#include <filesystem>
#include <gtest/gtest.h>
#include <runir/kr/dl/repository.hpp>
#include <runir/kr/policy/dl/incomplete_structural_termination.hpp>
#include <runir/kr/policy/dl/parser.hpp>
#include <runir/kr/policy/dl/structural_termination.hpp>
#include <runir/kr/policy/repository.hpp>
#include <tyr/formalism/planning/parser.hpp>
#include <variant>

namespace runir::tests
{

namespace
{

auto gripper_domain() -> std::filesystem::path { return benchmark_path("classical/tests/gripper/domain.pddl"); }

}  // namespace

TEST(RunirTests, PolicyIncompleteStructuralTerminationMapsNumericalOpponent)
{
    const auto planning_domain = tyr::formalism::Parser(gripper_domain()).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto module_ =
        kr::policy::dl::parse_module(read_fixture("kr/policy/dl/incomplete_numerical_opponent.module"), planning_domain.domain(), *repository);

    const auto result = kr::policy::dl::incomplete_structural_termination(module_);
    const auto numericals = module_.features<kr::dl::NumericalTag>();

    ASSERT_FALSE(result.is_terminating());
    ASSERT_EQ(numericals.size(), 1);
    ASSERT_EQ(result.surviving_rules.size(), 2);
    const auto& decreasing = result.surviving_rules.front();
    ASSERT_EQ(decreasing.blocking_reasons.size(), 1);
    const auto& reason = decreasing.blocking_reasons.front();
    ASSERT_TRUE(std::holds_alternative<kr::policy::dl::NumericalFeatureView>(reason.feature));
    EXPECT_EQ(std::get<kr::policy::dl::NumericalFeatureView>(reason.feature), numericals.front());
    ASSERT_EQ(reason.opposing_rules.size(), 1);
    EXPECT_EQ(reason.opposing_rules.front(), result.surviving_rules.back().rule);
}

TEST(RunirTests, PolicyIncompleteStructuralTerminationUsesMemorySeparation)
{
    const auto planning_domain = tyr::formalism::Parser(gripper_domain()).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto module_ = kr::policy::dl::parse_module(read_fixture("kr/policy/dl/separated_boolean.module"), planning_domain.domain(), *repository);

    const auto result = kr::policy::dl::incomplete_structural_termination(module_);

    EXPECT_TRUE(result.is_terminating());
    EXPECT_TRUE(result.surviving_rules.empty());
    EXPECT_TRUE(kr::policy::dl::structural_termination(module_).is_terminating());
}

TEST(RunirTests, PolicyIncompleteStructuralTerminationSeparatedRegisterLoadDoesNotBlockDecrease)
{
    const auto planning_domain = tyr::formalism::Parser(gripper_domain()).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto module_ = kr::policy::dl::parse_module(read_fixture("kr/policy/dl/incomplete_register_load.module"), planning_domain.domain(), *repository);

    const auto result = kr::policy::dl::incomplete_structural_termination(module_);

    ASSERT_FALSE(result.is_terminating());
    ASSERT_EQ(result.surviving_rules.size(), 1);
    EXPECT_EQ(result.surviving_rules.front().rule.symbol(), "r2");
    EXPECT_TRUE(result.surviving_rules.front().blocking_reasons.empty());
}

TEST(RunirTests, PolicyIncompleteStructuralTerminationHasNoFeatureLimit)
{
    const auto planning_domain = tyr::formalism::Parser(gripper_domain()).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto module_ = kr::policy::dl::parse_module(read_fixture("kr/policy/dl/incomplete_many_features.module"), planning_domain.domain(), *repository);

    const auto result = kr::policy::dl::incomplete_structural_termination(module_);

    EXPECT_TRUE(result.is_terminating());
    EXPECT_EQ(module_.features<kr::dl::NumericalTag>().size(), 15);
}

TEST(RunirTests, PolicyIncompleteStructuralTerminationAcyclicCallIsLocallyTerminating)
{
    const auto planning_domain = tyr::formalism::Parser(gripper_domain()).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto program = kr::policy::dl::parse_program(read_fixture("kr/policy/dl/incomplete_acyclic_calls.program"), planning_domain.domain(), *repository);

    const auto result = kr::policy::dl::incomplete_structural_termination(program);

    ASSERT_TRUE(result.is_terminating());
    ASSERT_EQ(result.module_results.size(), 2);
    for (const auto& module_result : result.module_results)
        EXPECT_TRUE(module_result.is_terminating());
    EXPECT_TRUE(result.recursive_call_rules.empty());
}

TEST(RunirTests, PolicyIncompleteStructuralTerminationReportsRecursiveCalls)
{
    const auto planning_domain = tyr::formalism::Parser(gripper_domain()).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto program = kr::policy::dl::parse_program(read_fixture("kr/policy/dl/incomplete_recursive_calls.program"), planning_domain.domain(), *repository);

    const auto result = kr::policy::dl::incomplete_structural_termination(program);

    EXPECT_FALSE(result.is_terminating());
    EXPECT_EQ(result.module_results.size(), 2);
    for (const auto& module_result : result.module_results)
        EXPECT_TRUE(module_result.is_terminating());
    EXPECT_EQ(result.recursive_call_rules.size(), 2);
}

TEST(RunirTests, PolicyIncompleteStructuralTerminationAcyclicEmptyProgramIsTerminating)
{
    const auto planning_domain = tyr::formalism::Parser(gripper_domain()).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto program = kr::policy::dl::parse_program(read_fixture("kr/policy/dl/acyclic_empty.program"), planning_domain.domain(), *repository);

    const auto result = kr::policy::dl::incomplete_structural_termination(program);

    EXPECT_TRUE(result.is_terminating());
    EXPECT_EQ(result.module_results.size(), 2);
    EXPECT_TRUE(result.recursive_call_rules.empty());
}

TEST(RunirTests, PolicyIncompleteStructuralTerminationOneMemoryBarmanIsTerminating)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto module_ = kr::policy::dl::parse_module(read_fixture("kr/policy/dl/barman.module"), planning_domain.domain(), *repository);

    EXPECT_TRUE(kr::policy::dl::incomplete_structural_termination(module_).is_terminating());
}

TEST(RunirTests, PolicyIncompleteStructuralTerminationOneMemoryRequiresR3MarkedComplementaryConditions)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto module_ = kr::policy::dl::parse_module(read_fixture("kr/policy/dl/r3_complementary.module"), planning_domain.domain(), *repository);

    EXPECT_TRUE(kr::policy::dl::incomplete_structural_termination(module_).is_terminating());
}

TEST(RunirTests, PolicyIncompleteStructuralTerminationOneMemoryBooleanOscillatorReportsBlockingReasons)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto module_ = kr::policy::dl::parse_module(read_fixture("kr/policy/dl/oscillator.module"), planning_domain.domain(), *repository);

    const auto result = kr::policy::dl::incomplete_structural_termination(module_);
    const auto booleans = module_.features<kr::dl::BooleanTag>();
    ASSERT_FALSE(result.is_terminating());
    ASSERT_EQ(result.surviving_rules.size(), 2);
    ASSERT_EQ(booleans.size(), 1);
    for (const auto& surviving : result.surviving_rules)
    {
        ASSERT_EQ(surviving.blocking_reasons.size(), 1);
        const auto& reason = surviving.blocking_reasons.front();
        ASSERT_TRUE(std::holds_alternative<kr::policy::dl::BooleanFeatureView>(reason.feature));
        EXPECT_EQ(std::get<kr::policy::dl::BooleanFeatureView>(reason.feature).index(), booleans.front().index());
        ASSERT_EQ(reason.opposing_rules.size(), 1);
        EXPECT_NE(reason.opposing_rules.front().index(), surviving.rule.index());
    }
}

}  // namespace runir::tests
