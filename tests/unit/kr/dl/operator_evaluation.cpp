// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "planning_fixtures.hpp"

#include <fmt/format.h>
#include <gtest/gtest.h>
#include <limits>
#include <runir/kr/database/syntax/query_repository.hpp>
#include <runir/kr/dl/repository.hpp>
#include <runir/kr/dl/semantics/builder.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/evaluation.hpp>
#include <runir/kr/dl/semantics/evaluation_storage.hpp>
#include <runir/kr/dl/semantics/formatter.hpp>
#include <runir/kr/dl/semantics/state_evaluation_context.hpp>
#include <runir/kr/dl/semantics/syntactic_complexity.hpp>
#include <string>
#include <tyr/planning/states/state_repository.hpp>

namespace runir::tests
{
namespace
{

auto wrap_boolean(runir::kr::dl::ConstructorRepository& repository, auto boolean)
{
    auto data = urd::data<runir::kr::dl::Constructor<runir::kr::dl::BooleanTag>>(boolean.index(), false);
    return repository.insert(data).first;
}

auto wrap_numerical(runir::kr::dl::ConstructorRepository& repository, auto numerical)
{
    auto data = urd::data<runir::kr::dl::Constructor<runir::kr::dl::NumericalTag>>(numerical.index(), false);
    return repository.insert(data).first;
}

auto boolean_constant(runir::kr::dl::ConstructorRepository& repository, bool value)
{
    auto data = urd::data<runir::kr::dl::Boolean<runir::kr::dl::SemanticFamily, runir::kr::dl::BooleanConstantTag>>(value);
    return wrap_boolean(repository, repository.insert(data).first);
}

auto numerical_constant(runir::kr::dl::ConstructorRepository& repository, ygg::uint_t value)
{
    auto data = urd::data<runir::kr::dl::Numerical<runir::kr::dl::SemanticFamily, runir::kr::dl::NumericalConstantTag>>(value);
    return wrap_numerical(repository, repository.insert(data).first);
}

template<runir::kr::dl::ComparisonTag Tag>
auto numerical_comparison(runir::kr::dl::ConstructorRepository& repository, auto lhs, auto rhs)
{
    auto data = urd::data<runir::kr::dl::Boolean<runir::kr::dl::SemanticFamily, Tag>>(lhs.index(), rhs.index());
    return wrap_boolean(repository, repository.insert(data).first);
}

template<runir::kr::dl::ComparisonTag Tag>
auto boolean_comparison(runir::kr::dl::ConstructorRepository& repository, auto lhs, auto rhs)
{
    auto data = urd::data<runir::kr::dl::Boolean<runir::kr::dl::SemanticFamily, Tag>>(lhs.index(), rhs.index());
    return wrap_boolean(repository, repository.insert(data).first);
}

template<runir::kr::dl::NumericalBinaryTag Tag>
auto numerical_binary(runir::kr::dl::ConstructorRepository& repository, auto lhs, auto rhs)
{
    auto data = urd::data<runir::kr::dl::Numerical<runir::kr::dl::SemanticFamily, Tag>>(lhs.index(), rhs.index());
    return wrap_numerical(repository, repository.insert(data).first);
}

template<runir::kr::dl::LogicalBinaryTag Tag>
auto logical_binary(runir::kr::dl::ConstructorRepository& repository, auto lhs, auto rhs)
{
    auto data = urd::data<runir::kr::dl::Boolean<runir::kr::dl::SemanticFamily, Tag>>(lhs.index(), rhs.index());
    return wrap_boolean(repository, repository.insert(data).first);
}

auto logical_not(runir::kr::dl::ConstructorRepository& repository, auto boolean)
{
    auto data = urd::data<runir::kr::dl::Boolean<runir::kr::dl::SemanticFamily, runir::kr::dl::NotTag>>(boolean.index());
    return wrap_boolean(repository, repository.insert(data).first);
}

}  // namespace

TEST(RunirTests, ComparisonsAndConstantsEvaluateAndFormat)
{
    auto search = make_gripper_ground_context();
    const auto& task = search->task;
    const auto state = tyr::planning::share(*search->state_repository, tyr::planning::initial_state(*search->state_repository, *search->axiom_evaluator));

    auto repository = std::make_shared<runir::kr::dl::ConstructorRepository>(task->repository());
    auto& repo = *repository;

    // c_top -> n_count(c_top)
    auto top_data = urd::data<runir::kr::dl::Concept<runir::kr::dl::SemanticFamily, runir::kr::dl::TopTag>>();
    auto top = repo.insert(top_data).first;
    auto top_ctor_data = urd::data<runir::kr::dl::Constructor<runir::kr::dl::ConceptTag>>(top.index(), false);
    auto top_ctor = repo.insert(top_ctor_data).first;

    auto count_data = urd::data<runir::kr::dl::Numerical<runir::kr::dl::SemanticFamily, runir::kr::dl::CountTag>>(top_ctor.index());
    auto count = repo.insert(count_data).first;
    auto count_ctor = wrap_numerical(repo, count);

    // Evaluation context over the initial state.
    auto builder = runir::kr::dl::semantics::Builder();
    auto denotation_repository = runir::kr::dl::semantics::DenotationRepository(task->repository());
    auto storage = runir::kr::dl::semantics::EvaluationStorage(denotation_repository);
    auto context = runir::kr::dl::semantics::StateEvaluationContext<tyr::GroundTag>(state, builder, storage);

    // |c_top| is the number of objects; build n_const with exactly that value.
    const auto num_objects = runir::kr::dl::semantics::evaluate<tyr::GroundTag>(count_ctor, context).value();
    EXPECT_GT(num_objects, 0u);

    auto n_const_eq = numerical_constant(repo, num_objects);
    auto n_const_zero = numerical_constant(repo, 0);

    // Numerical comparisons against |c_top|.
    EXPECT_TRUE(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(
                    numerical_comparison<runir::kr::dl::EqTag<runir::kr::dl::NumericalTag>>(repo, count_ctor, n_const_eq),
                    context)
                    .value());
    EXPECT_FALSE(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(
                     numerical_comparison<runir::kr::dl::NeqTag<runir::kr::dl::NumericalTag>>(repo, count_ctor, n_const_eq),
                     context)
                     .value());
    EXPECT_FALSE(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(
                     numerical_comparison<runir::kr::dl::LtTag<runir::kr::dl::NumericalTag>>(repo, count_ctor, n_const_eq),
                     context)
                     .value());
    EXPECT_TRUE(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(
                    numerical_comparison<runir::kr::dl::LeTag<runir::kr::dl::NumericalTag>>(repo, count_ctor, n_const_eq),
                    context)
                    .value());
    EXPECT_TRUE(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(
                    numerical_comparison<runir::kr::dl::GtTag<runir::kr::dl::NumericalTag>>(repo, count_ctor, n_const_zero),
                    context)
                    .value());
    EXPECT_TRUE(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(
                    numerical_comparison<runir::kr::dl::GeTag<runir::kr::dl::NumericalTag>>(repo, count_ctor, n_const_eq),
                    context)
                    .value());

    // Boolean constants and comparisons.
    auto b_true = boolean_constant(repo, true);
    auto b_false = boolean_constant(repo, false);
    EXPECT_TRUE(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(b_true, context).value());
    EXPECT_FALSE(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(b_false, context).value());
    EXPECT_TRUE(
        runir::kr::dl::semantics::evaluate<tyr::GroundTag>(boolean_comparison<runir::kr::dl::EqTag<runir::kr::dl::BooleanTag>>(repo, b_true, b_true), context)
            .value());
    EXPECT_FALSE(
        runir::kr::dl::semantics::evaluate<tyr::GroundTag>(boolean_comparison<runir::kr::dl::EqTag<runir::kr::dl::BooleanTag>>(repo, b_true, b_false), context)
            .value());
    EXPECT_TRUE(
        runir::kr::dl::semantics::evaluate<tyr::GroundTag>(boolean_comparison<runir::kr::dl::NeqTag<runir::kr::dl::BooleanTag>>(repo, b_true, b_false), context)
            .value());

    // Formatting round-trips the keywords and nested children.
    const auto lt = numerical_comparison<runir::kr::dl::LtTag<runir::kr::dl::NumericalTag>>(repo, count_ctor, n_const_zero);
    EXPECT_EQ(runir::kr::dl::semantics::syntactic_complexity(lt), 4);
    const auto formatted = fmt::format("{}", lt);
    EXPECT_NE(formatted.find("n_lt"), std::string::npos) << formatted;
    EXPECT_NE(formatted.find("n_count"), std::string::npos) << formatted;
    EXPECT_NE(formatted.find("c_top"), std::string::npos) << formatted;
    EXPECT_NE(formatted.find("n_const"), std::string::npos) << formatted;

    const auto b_eq = boolean_comparison<runir::kr::dl::EqTag<runir::kr::dl::BooleanTag>>(repo, b_true, b_false);
    EXPECT_EQ(runir::kr::dl::semantics::syntactic_complexity(b_eq), 3);
    const auto b_formatted = fmt::format("{}", b_eq);
    EXPECT_NE(b_formatted.find("b_eq"), std::string::npos) << b_formatted;
    EXPECT_NE(b_formatted.find("b_const"), std::string::npos) << b_formatted;
}

TEST(RunirTests, ArithmeticAndLogicalOperatorsEvaluateAndFormat)
{
    auto search = make_gripper_ground_context();
    const auto& task = search->task;
    const auto state = tyr::planning::share(*search->state_repository, tyr::planning::initial_state(*search->state_repository, *search->axiom_evaluator));

    auto repository = std::make_shared<runir::kr::dl::ConstructorRepository>(task->repository());
    auto& repo = *repository;

    auto builder = runir::kr::dl::semantics::Builder();
    auto denotation_repository = runir::kr::dl::semantics::DenotationRepository(task->repository());
    auto storage = runir::kr::dl::semantics::EvaluationStorage(denotation_repository);
    auto context = runir::kr::dl::semantics::StateEvaluationContext<tyr::GroundTag>(state, builder, storage);

    constexpr auto inf = std::numeric_limits<ygg::uint_t>::max();
    auto two = numerical_constant(repo, 2);
    auto five = numerical_constant(repo, 5);
    auto zero = numerical_constant(repo, 0);

    // Arithmetic.
    EXPECT_EQ(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(numerical_binary<runir::kr::dl::AddTag>(repo, two, five), context).value(), 7u);
    EXPECT_EQ(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(numerical_binary<runir::kr::dl::SubTag>(repo, two, five), context).value(),
              0u);  // saturates at 0
    EXPECT_EQ(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(numerical_binary<runir::kr::dl::SubTag>(repo, five, two), context).value(), 3u);
    EXPECT_EQ(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(numerical_binary<runir::kr::dl::MulTag>(repo, two, five), context).value(), 10u);
    EXPECT_EQ(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(numerical_binary<runir::kr::dl::DivTag>(repo, five, two), context).value(), 2u);
    EXPECT_EQ(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(numerical_binary<runir::kr::dl::DivTag>(repo, five, zero), context).value(),
              inf);  // div by zero -> inf
    EXPECT_EQ(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(numerical_binary<runir::kr::dl::MinTag>(repo, two, five), context).value(), 2u);
    EXPECT_EQ(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(numerical_binary<runir::kr::dl::MaxTag>(repo, two, five), context).value(), 5u);

    // Logical.
    auto b_true = boolean_constant(repo, true);
    auto b_false = boolean_constant(repo, false);
    EXPECT_FALSE(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(logical_binary<runir::kr::dl::AndTag>(repo, b_true, b_false), context).value());
    EXPECT_TRUE(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(logical_binary<runir::kr::dl::AndTag>(repo, b_true, b_true), context).value());
    EXPECT_TRUE(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(logical_binary<runir::kr::dl::OrTag>(repo, b_true, b_false), context).value());
    EXPECT_FALSE(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(logical_binary<runir::kr::dl::OrTag>(repo, b_false, b_false), context).value());
    EXPECT_TRUE(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(logical_not(repo, b_false), context).value());
    EXPECT_FALSE(runir::kr::dl::semantics::evaluate<tyr::GroundTag>(logical_not(repo, b_true), context).value());

    // Formatting.
    const auto add = numerical_binary<runir::kr::dl::AddTag>(repo, two, five);
    EXPECT_EQ(runir::kr::dl::semantics::syntactic_complexity(add), 3);
    const auto add_formatted = fmt::format("{}", add);
    EXPECT_NE(add_formatted.find("n_add"), std::string::npos) << add_formatted;

    const auto and_not = logical_binary<runir::kr::dl::AndTag>(repo, b_true, logical_not(repo, b_false));
    EXPECT_EQ(runir::kr::dl::semantics::syntactic_complexity(and_not), 4);
    const auto and_formatted = fmt::format("{}", and_not);
    EXPECT_NE(and_formatted.find("b_and"), std::string::npos) << and_formatted;
    EXPECT_NE(and_formatted.find("b_not"), std::string::npos) << and_formatted;
}

}  // namespace runir::tests
