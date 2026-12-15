// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"
#include "runir/kr/classifier/declarations.hpp"

#include <concepts>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <runir/kr/dl/syntax/repository.hpp>
#include <runir/kr/errors.hpp>
#include <runir/kr/policy/syntax/formatter.hpp>
#include <runir/kr/classifier/syntax/classifier_data.hpp>
#include <runir/kr/classifier/syntax/classifier_view.hpp>
#include <runir/kr/classifier/syntax/parser.hpp>
#include <runir/kr/classifier/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/classifier/syntax/syntactic_complexity.hpp>
#include <string>
#include <tyr/formalism/planning/parser.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::tests
{
namespace
{

template<typename Entity>
using View = urd::index_view<Entity, kr::policy::Repository>;

template<typename Entity>
concept IndexedDataView = std::constructible_from<urd::index<Entity>, ygg::uint_t> && std::totally_ordered<urd::index<Entity>>
                          && std::totally_ordered<urd::data<Entity>> && std::totally_ordered<View<Entity>>;

using Literal = kr::classifier::ClassifierLiteral;
using Clause = kr::classifier::ClassifierClause;
using Classifier = kr::classifier::Classifier;

static_assert(IndexedDataView<Literal> && std::same_as<View<Literal>, kr::classifier::ClassifierLiteralView>
              && requires(urd::data<Literal>& data, const View<Literal>& view) {
                     data.index;
                     data.feature;
                     data.polarity;
                     view.index();
                     view.feature();
                     view.polarity();
                 });
static_assert(IndexedDataView<Clause> && std::same_as<View<Clause>, kr::classifier::ClassifierClauseView>
              && requires(urd::data<Clause>& data, const View<Clause>& view) {
                     data.index;
                     data.literals;
                     view.index();
                     view.literals();
                 });
static_assert(IndexedDataView<Classifier> && std::same_as<View<Classifier>, kr::classifier::ClassifierView>
              && requires(urd::data<Classifier>& data, const View<Classifier>& view) {
                     data.index;
                     data.symbol;
                     data.features;
                     data.clauses;
                     view.index();
                     view.symbol();
                     view.features();
                     view.clauses();
                 });

struct Fixture
{
    tyr::formalism::PlanningDomain planning_domain;
    kr::dl::ConstructorRepositoryPtr dl_repository;
    kr::policy::RepositoryPtr repository;

    Fixture() :
        planning_domain(tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain()),
        dl_repository(std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository())),
        repository(std::make_shared<kr::policy::Repository>(dl_repository))
    {
    }

    [[nodiscard]] tyr::formalism::DomainView domain() const { return planning_domain.domain(); }
};

}  // namespace

TEST(RunirTests, UnsClassifierParsesAndFormats)
{
    Fixture fixture;

    const auto description = read_fixture("kr/classifier/positive.classifier");
    auto classifier = kr::classifier::parse_classifier(description, fixture.domain(), *fixture.repository);

    EXPECT_EQ(classifier.symbol(), "c0");

    std::size_t num_features = 0;
    for (auto feature : classifier.features())
    {
        (void) feature;
        ++num_features;
    }
    EXPECT_EQ(num_features, 3u);
    EXPECT_EQ(fmt::format("{}", classifier.features().front()),
              "(:boolean\n"
              "    (:symbol some_ball)\n"
              "    (:expression (b_nonempty (c_top)))\n"
              ")");
    EXPECT_EQ(fmt::format("{}", classifier.clauses().front().literals()[0]), "some_ball");
    EXPECT_EQ(fmt::format("{}", classifier.clauses().front().literals()[1]), "(not no_object)");

    const auto feature = classifier.features().front();
    const auto concrete_complexity = std::visit([](auto concrete) { return kr::dl::semantics::syntactic_complexity(concrete.feature()); }, feature.variant());
    EXPECT_EQ(kr::features::syntactic_complexity(feature), concrete_complexity);
    EXPECT_EQ(concrete_complexity, kr::dl::semantics::syntactic_complexity(std::visit([](auto concrete) { return concrete.feature(); }, feature.variant())));
    EXPECT_EQ(kr::classifier::syntactic_complexity(classifier), 7);
    auto empty_data = urd::data<kr::classifier::Classifier>(std::string("empty"), {}, {});
    EXPECT_EQ(kr::classifier::syntactic_complexity(fixture.repository->insert(empty_data).first), 0);

    const auto formatted = fmt::format("{}", classifier);
    EXPECT_EQ(formatted.find("(:boolean (:symbol"), std::string::npos) << formatted;
    EXPECT_NE(formatted.find("(:expression (b_nonempty (c_top)))"), std::string::npos) << formatted;
    EXPECT_EQ(formatted.find(std::string(":") + "description"), std::string::npos) << formatted;
    const auto reparsed = kr::classifier::parse_classifier(formatted, fixture.domain(), *fixture.repository);
    EXPECT_EQ(fmt::format("{}", reparsed), formatted);
}

TEST(RunirTests, UnsClassifierInterningIsStructural)
{
    Fixture fixture;

    const auto description = read_fixture("kr/classifier/interning.classifier");

    auto first = kr::classifier::parse_classifier(description, fixture.domain(), *fixture.repository);
    auto second = kr::classifier::parse_classifier(description, fixture.domain(), *fixture.repository);
    EXPECT_EQ(first.index(), second.index());
}

TEST(RunirTests, UnsClassifierRejectsUnknownFeatureSymbol)
{
    Fixture fixture;

    const auto description = read_fixture("kr/classifier/unknown_feature.classifier");

    try
    {
        (void) kr::classifier::parse_classifier(description, fixture.domain(), *fixture.repository);
        FAIL() << "Expected unknown feature parsing to fail.";
    }
    catch (const kr::UndefinedSymbolError& error)
    {
        const auto message = std::string(error.what());
        EXPECT_NE(message.find("In line 15:"), std::string::npos) << message;
        EXPECT_NE(message.find("                (and b)"), std::string::npos) << message;
        ASSERT_TRUE(error.diagnostic().location.has_value());
        EXPECT_EQ(error.diagnostic().location->column(), 22);
        EXPECT_EQ(error.diagnostic().location->end() - error.diagnostic().location->begin(), 1);
    }
}

TEST(RunirTests, UnsClassifierRejectsRegistersAndArguments)
{
    Fixture fixture;

    for (const auto* expression : { "(b_nonempty (c_register 0))", "(b_argument 0)" })
    {
        const auto description =
            std::string("(:classifier (:symbol c0) (:features (:boolean (:symbol a) (:expression ") + expression + "))) (:expression (or (and a))))";
        try
        {
            (void) kr::classifier::parse_classifier(description, fixture.domain(), *fixture.repository);
            FAIL() << "Expected a classifier with " << expression << " to fail.";
        }
        catch (const kr::InvalidExpressionError& error)
        {
            EXPECT_NE(std::string(error.what()).find("not supported in classifiers"), std::string::npos) << error.what();
            EXPECT_TRUE(error.diagnostic().location.has_value());
        }
    }
}

}  // namespace runir::tests
