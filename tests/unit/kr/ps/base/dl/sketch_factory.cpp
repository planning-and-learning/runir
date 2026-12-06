// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"

#include <fmt/format.h>
#include <gtest/gtest.h>
#include <runir/kr/database/syntax/query_repository.hpp>
#include <runir/kr/dl/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/syntactic_complexity.hpp>
#include <runir/kr/ps/base/dl/parser.hpp>
#include <runir/kr/ps/base/dl/sketch_factory.hpp>
#include <runir/kr/ps/base/formatter.hpp>
#include <runir/kr/ps/base/repository.hpp>
#include <runir/kr/ps/base/syntactic_complexity.hpp>
#include <stdexcept>
#include <string_view>
#include <tyr/formalism/planning/parser.hpp>
#include <yggdrasil/formatting/cista_formatters.hpp>

namespace runir::tests
{

TEST(RunirTests, FranceEtAlAaai2021SketchFactoriesParse)
{
    struct Case
    {
        std::string_view domain;
        kr::ps::base::dl::SketchSpecification specification;
    };

    const Case cases[] {
        { "classical/tests/gripper/domain.pddl", kr::ps::base::dl::SketchSpecification::GRIPPER_FRANCE_ET_AL_AAAI2021 },
        { "classical/tests/blocks_3/domain.pddl", kr::ps::base::dl::SketchSpecification::BLOCKS3OPS_FRANCE_ET_AL_AAAI2021 },
        { "classical/tests/spanner/domain.pddl", kr::ps::base::dl::SketchSpecification::SPANNER_FRANCE_ET_AL_AAAI2021 },
        { "classical/tests/delivery/domain.pddl", kr::ps::base::dl::SketchSpecification::DELIVERY_FRANCE_ET_AL_AAAI2021 },
    };

    for (const auto& test_case : cases)
    {
        const auto planning_domain = tyr::formalism::Parser(benchmark_path(test_case.domain)).domain();
        auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
        auto repository = std::make_shared<kr::ps::base::Repository>(dl_repository);
        const auto sketch = kr::ps::base::dl::SketchFactory::create(test_case.specification, planning_domain.domain(), *repository);

        EXPECT_EQ(sketch.index(), urd::index<kr::ps::base::Sketch>(0));
        EXPECT_EQ(repository->template size<kr::ps::base::Sketch>(), 1);
        const auto formatted = fmt::format("{}", sketch);
        EXPECT_EQ(fmt::format("{}", kr::ps::base::dl::parse_sketch(formatted, planning_domain.domain(), *repository)), formatted);
    }
}

TEST(RunirTests, RejectsUnknownSketchFactorySpecification)
{
    EXPECT_THROW(
        try {
            static_cast<void>(kr::ps::base::dl::SketchFactory::create_description(static_cast<kr::ps::base::dl::SketchSpecification>(255)));
        } catch (const std::runtime_error& error) {
            EXPECT_STREQ(error.what(), "Unknown sketch specification: 255.");
            throw;
        },
        std::runtime_error);
}

TEST(RunirTests, PolicySketchParserParsesConditionsAndEffects)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::ps::base::Repository>(dl_repository);

    const auto sketch = kr::ps::base::dl::parse_sketch(read_fixture("kr/dl/grammar/policy_parser.sketch"), planning_domain.domain(), *repository);

    EXPECT_EQ(sketch.index(), urd::index<kr::ps::base::Sketch>(0));
    EXPECT_EQ(repository->template size<kr::ps::base::Sketch>(), 1);
    EXPECT_EQ(repository->template size<kr::ps::Rule<kr::BaseFamilyTag>>(), 2);
    EXPECT_EQ((repository->template size<kr::ps::Feature<kr::BaseFamilyTag, kr::dl::BooleanTag>>()), 2);
    EXPECT_EQ((repository->template size<kr::ps::Feature<kr::BaseFamilyTag, kr::dl::NumericalTag>>()), 1);

    const auto first_rule = sketch.rules()[0];
    EXPECT_EQ(first_rule.symbol(), "ready-rule");
    EXPECT_EQ(fmt::format("{}", first_rule.conditions().front()), "(positive r)");
    EXPECT_EQ(fmt::format("{}", first_rule.effects().front()), "(negative r)");

    const auto formatted = fmt::format("{}", sketch);
    EXPECT_EQ(fmt::format("{}", kr::ps::base::dl::parse_sketch(formatted, planning_domain.domain(), *repository)), formatted);
    const auto feature = sketch.template features<kr::dl::BooleanTag>().front();
    const auto concrete_complexity = std::visit([](auto concrete) { return kr::dl::semantics::syntactic_complexity(concrete.feature()); }, feature.variant());
    EXPECT_EQ(kr::ps::syntactic_complexity(feature), concrete_complexity);
    EXPECT_EQ(concrete_complexity, kr::dl::semantics::syntactic_complexity(std::visit([](auto concrete) { return concrete.feature(); }, feature.variant())));
    EXPECT_EQ(kr::ps::base::syntactic_complexity(sketch), 6);
}

}  // namespace runir::tests
