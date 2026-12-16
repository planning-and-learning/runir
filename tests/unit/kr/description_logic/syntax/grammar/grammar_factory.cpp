// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"

#include <fmt/format.h>
#include <gtest/gtest.h>
#include <runir/kr/description_logic/syntax/cnf_grammar/repository.hpp>
#include <runir/kr/description_logic/syntax/cnf_grammar/formatter.hpp>
#include <runir/kr/description_logic/syntax/cnf_grammar/translate.hpp>
#include <runir/kr/description_logic/syntax/grammar/repository.hpp>
#include <runir/kr/description_logic/syntax/grammar/formatter.hpp>
#include <runir/kr/description_logic/syntax/grammar/grammar_factory.hpp>
#include <runir/kr/description_logic/syntax/grammar/parser.hpp>
#include <stdexcept>
#include <string>
#include <tyr/formalism/planning/parser.hpp>
#include <yggdrasil/serialization/json.hpp>

namespace runir::tests
{

TEST(RunirTests, RejectsUnknownGrammarFactorySpecification)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    const auto domain = planning_domain.domain();

    EXPECT_THROW(
        try {
            static_cast<void>(kr::description_logic::grammar::GrammarFactory::create_description(static_cast<kr::description_logic::grammar::GrammarSpecification>(255), domain));
        } catch (const std::runtime_error& error) {
            EXPECT_STREQ(error.what(), "Unknown grammar specification: 255.");
            throw;
        },
        std::runtime_error);
}

TEST(RunirTests, GrammarFactoryFixturesMatch)
{
    using GrammarTag = kr::description_logic::grammar::GrammarTag;
    const auto suite = load_fixture_json("kr/description_logic/grammar/factory.json");
    const auto& cases = ygg::common::as_array(ygg::common::require_member(ygg::common::as_object(suite, "suite"), "cases", "suite"), "suite.cases");

    for (const auto& value : cases)
    {
        const auto& test_case = ygg::common::as_object(value, "case");
        const auto planning_domain = tyr::formalism::Parser(benchmark_path(ygg::common::as_string(test_case, "domain_file", "case"))).domain();
        const auto domain = planning_domain.domain();
        auto repository = std::make_shared<kr::description_logic::grammar::Repository>(planning_domain.repository());
        const auto grammar = kr::description_logic::grammar::GrammarFactory::create(kr::description_logic::grammar::GrammarSpecification::FRANCE_ET_AL_AAAI2021, domain, *repository);
        const auto formatted = fmt::format("{}", grammar);
        EXPECT_EQ(formatted, read_fixture(ygg::common::as_string(test_case, "grammar_file", "case")));
        const auto reparsed_grammar = kr::description_logic::grammar::parse_grammar(formatted, domain, *repository);
        EXPECT_EQ(grammar, reparsed_grammar);
        EXPECT_EQ(grammar.index(), urd::index<GrammarTag>(0));
        EXPECT_EQ(reparsed_grammar.index(), grammar.index());
        EXPECT_EQ(grammar.context().template size<GrammarTag>(), 1);

        auto cnf_repository = std::make_shared<kr::description_logic::cnf_grammar::Repository>(planning_domain.repository());
        const auto cnf = kr::description_logic::cnf_grammar::translate(grammar, *cnf_repository);
        const auto cnf_formatted = fmt::format("{}", cnf);
        EXPECT_EQ(cnf_formatted, read_fixture(ygg::common::as_string(test_case, "cnf_file", "case")));
        const auto reparsed = kr::description_logic::grammar::parse_grammar(cnf_formatted, domain, *repository);
        EXPECT_EQ(cnf, kr::description_logic::cnf_grammar::translate(reparsed, *cnf_repository));
        EXPECT_EQ(reparsed.index(), urd::index<GrammarTag>(1));
        EXPECT_EQ(grammar.context().template size<GrammarTag>(), 2);
    }
}

}  // namespace runir::tests
