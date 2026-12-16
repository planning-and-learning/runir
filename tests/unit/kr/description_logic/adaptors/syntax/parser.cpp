// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"

#include <algorithm>
#include <concepts>
#include <fmt/format.h>
#include <functional>
#include <gtest/gtest.h>
#include <optional>
#include <runir/kr/relational/syntax/repository.hpp>
#include <runir/kr/description_logic/syntax/grammar/repository.hpp>
#include <runir/kr/description_logic/syntax/grammar/parser.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/description_logic/semantics/denotation_repository.hpp>
#include <runir/kr/description_logic/semantics/formatter.hpp>
#include <runir/kr/errors.hpp>
#include <runir/kr/description_logic/adaptors/syntax/parser.hpp>
#include <runir/kr/policy/syntax/parser.hpp>
#include <runir/kr/policy/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/policy/syntax/syntactic_complexity.hpp>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <tyr/formalism/planning/parser.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>
#include <yggdrasil/serialization/json.hpp>

namespace runir::tests
{
namespace
{

auto parse_gripper_domain() { return tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain(); }

template<typename Parse>
void expect_error_containing(Parse parse, const std::string& expected)
{
    try
    {
        parse();
        FAIL() << "Expected parsing to fail.";
    }
    catch (const std::runtime_error& error)
    {
        EXPECT_NE(std::string(error.what()).find(expected), std::string::npos) << error.what();
    }
}

}  // namespace

TEST(RunirTests, PolicyParserNegativeFixtures)
{
    const auto planning_domain = parse_gripper_domain();
    const auto domain = planning_domain.domain();
    auto repository = std::make_shared<kr::policy::Repository>(planning_domain.repository());
    const auto suite = load_fixture_json("kr/policy/parser_negative.json");
    const auto& cases = ygg::common::as_array(ygg::common::require_member(ygg::common::as_object(suite, "suite"), "cases", "suite"), "suite.cases");

    for (const auto& value : cases)
    {
        const auto& test_case = ygg::common::as_object(value, "case");
        const auto parser = ygg::common::as_string(test_case, "parser", "case");

        const auto description = read_fixture(ygg::common::as_string(test_case, "file", "case"));
        const auto error = ygg::common::as_string(test_case, "error", "case");
        expect_error_containing(
            [&]
            {
                if (parser == "module")
                    static_cast<void>(kr::policy::parse_module(description, domain, *repository));
                else if (parser == "program")
                    static_cast<void>(kr::policy::parse_program(description, domain, *repository));
                else
                    throw std::runtime_error("Unknown parser fixture kind: " + parser);
            },
            error);
    }
}

TEST(RunirTests, PolicyModuleFormatterPreservesAlternativeRuleGrouping)
{
    const auto planning_domain = parse_gripper_domain();
    const auto domain = planning_domain.domain();
    auto repository = std::make_shared<kr::policy::Repository>(planning_domain.repository());
    const auto module_ = kr::policy::parse_module(read_fixture("kr/policy/parser/alternative_rules.module"), domain, *repository);

    ASSERT_EQ(module_.memory_transitions().size(), 1);
    ASSERT_EQ(module_.memory_transitions().front().size(), 2);
    const auto formatted = fmt::format("{}", module_);
    const auto symbol = std::string("(:symbol choose)");
    ASSERT_NE(formatted.find(symbol), std::string::npos) << formatted;
    EXPECT_EQ(formatted.find(symbol), formatted.rfind(symbol)) << formatted;

    const auto reparsed = kr::policy::parse_module(formatted, domain, *repository);
    ASSERT_EQ(reparsed.memory_transitions().size(), 1);
    EXPECT_EQ(reparsed.memory_transitions().front().size(), 2);
    EXPECT_EQ(fmt::format("{}", reparsed), formatted);
}

TEST(RunirTests, PolicyBacktrackRulesRoundTripWithoutTargetOrEffects)
{
    const auto planning_domain = parse_gripper_domain();
    const auto domain = planning_domain.domain();
    auto repository = std::make_shared<kr::policy::Repository>(planning_domain.repository());
    const auto description = R"((:module
      (:symbol pruning)
      (:arguments)
      (:registers)
      (:entry start)
      (:memory start done)
      (:features (:boolean (:symbol Bad) (:expression (b_nonempty (c_bot)))))
      (:rules
        (:rule (:symbol reject) (:expression (:source-memory start)
          (:backtrack (:conditions (positive Bad) (positive Bad)))
          (:backtrack (:conditions))))
        (:rule (:symbol advance) (:expression (:source-memory start) (:target-memory done)
          (:control (:conditions)))))
    ))";
    const auto module_ = kr::policy::parse_module(description, domain, *repository);
    ASSERT_EQ(module_.memory_transitions().size(), 2);
    const auto rules = module_.memory_transitions().front();
    ASSERT_EQ(rules.size(), 2);
    size_t condition_count = 0;
    for (const auto variant : rules)
        std::visit(
            [&](auto rule)
            {
                if constexpr (std::same_as<decltype(rule), kr::policy::RuleView<kr::policy::BacktrackTag>>)
                {
                    EXPECT_EQ(rule.source(), module_.entry_memory_state());
                    condition_count += rule.conditions().size();
                }
                else
                    ADD_FAILURE() << "Expected a backtrack rule.";
            },
            variant.variant());
    EXPECT_EQ(condition_count, 1);

    const auto formatted = fmt::format("{}", module_);
    EXPECT_NE(formatted.find("(:backtrack"), std::string::npos);
    const auto reparsed = kr::policy::parse_module(formatted, domain, *repository);
    EXPECT_EQ(reparsed, module_);
    EXPECT_EQ(fmt::format("{}", reparsed), formatted);
}

TEST(RunirTests, PolicyBacktrackRulesRejectInvalidTargetsAndConditions)
{
    const auto planning_domain = parse_gripper_domain();
    const auto domain = planning_domain.domain();
    auto repository = std::make_shared<kr::policy::Repository>(planning_domain.repository());
    const auto parse = [&](const std::string& expression)
    {
        return kr::policy::parse_module("(:module (:symbol pruning) (:arguments) (:registers) (:entry start) (:memory start done) (:features) "
                                             "(:rules (:rule (:symbol reject) (:expression (:source-memory start) "
                                                 + expression + "))))",
                                             domain,
                                             *repository);
    };
    expect_error_containing([&] { parse("(:target-memory done) (:backtrack (:conditions))"); }, "Backtrack rules must not declare a target");
    expect_error_containing([&] { parse("(:control (:conditions))"); }, "Transition rules require a target");
    expect_error_containing([&] { parse("(:backtrack (:conditions)) (:control (:conditions))"); }, "Transition rules require a target");
    expect_error_containing([&] { parse("(:target-memory done) (:control (:conditions)) (:backtrack (:conditions))"); },
                            "Backtrack rules must not declare a target");
    EXPECT_THROW(parse("(:backtrack (:conditions (positive missing)))"), kr::UndefinedSymbolError);
    EXPECT_THROW(parse("(:backtrack (:conditions) (:effects))"), ygg::diagnostics::ParseError);
}

TEST(RunirTests, RelationalExpressionsRoundTripAndRejectGenerationGrammars)
{
    const auto planning_domain = parse_gripper_domain();
    const auto domain = planning_domain.domain();
    auto grammar_repository = std::make_shared<kr::description_logic::grammar::Repository>(planning_domain.repository());
    auto policy_repository = std::make_shared<kr::policy::Repository>(planning_domain.repository());
    auto repository = policy_repository->get<kr::features::Repository>().pointer<kr::description_logic::Repository>();
    const auto scope = kr::policy::parse_module("(:module (:symbol scope) (:arguments) (:registers) (:entry start) (:memory start) (:features) (:rules))",
                                                domain,
                                                *policy_repository);
    // A query is read in a module's (or a classifier's) features, as a relational feature: here through c_project X over
    // its join with (q_concept X (c_top)).
    const auto in_module = [&](const std::string& expression) { return kr::description_logic::adaptors::parse_concept(expression, domain, scope, *policy_repository); };
    const auto projected = [](const std::string& query) { return "(c_project X (q_join " + query + " (q_concept X (c_top))))"; };
    const urd::Store<urd::sequence<std::string>> queries { R"((q_project () (q_atomic_state "at" (X Y))))",
                                                           R"((q_atomic_goal "at" false (X Y)))",
                                                           R"((q_join (q_rename (X) (q_concept a (c_top))) (q_concept Y (c_top))))",
                                                           R"((q_union (q_concept X (c_top)) (q_concept X (c_bot))))",
                                                           R"((q_difference (q_concept X (c_top)) (q_concept X (c_bot))))",
                                                           R"((q_generic_join (X Y) (Y X) (q_atomic_state "at" (X Y)) (q_concept X (c_top))))",
                                                           R"((q_select_equal X Y (q_role (X Y) (r_identity (c_top)))))",
                                                           R"((q_empty (X Y)))" };
    // Each round-trips as a module's feature; standalone DL and generation grammars reject it.
    auto features = std::string();
    for (size_t i = 0; i < queries.size(); ++i)
        features += fmt::format("(:relation (:symbol q{}) (:expression {}))", i, projected(queries[i]));
    features += R"((:relation (:symbol c) (:expression (c_project Y (q_atomic_state "at" (X Y))))))";
    features += R"((:relation (:symbol r) (:expression (r_project Y X (q_atomic_state "at" (X Y))))))";
    const auto module_text = "(:module (:symbol queries) (:arguments) (:registers) (:entry start) (:memory start) (:features " + features + ") (:rules))";
    const auto formatted = fmt::format("{}", kr::policy::parse_module(module_text, domain, *policy_repository));
    EXPECT_EQ(fmt::format("{}", kr::policy::parse_module(formatted, domain, *policy_repository)), formatted);
    for (const auto& query : queries)
    {
        expect_error_containing([&] { kr::description_logic::adaptors::parse_concept(projected(query), domain, *repository); },
                                "c_project reads a query, not a DL constructor");
        expect_error_containing([&] { kr::description_logic::grammar::parse_grammar("((c_0 " + projected(query) + "))", domain, *grammar_repository); },
                                "Relational expressions are not supported in generation grammars");
    }

    for (const auto* grammar : { R"(((c_0 (c_project X (q_atomic_state "at" (X Y))))))", R"(((r_0 (r_project X Y (q_atomic_state "at" (X Y))))))" })
        expect_error_containing([&] { kr::description_logic::grammar::parse_grammar(grammar, domain, *grammar_repository); },
                                "Relational expressions are not supported in generation grammars");

    // Generation grammars accept only what generation enumerates.
    for (const auto& [grammar, expected] : urd::Store<urd::sequence<std::pair<std::string, std::string>>> {
             { "((c_0 (c_register 0)))", "Registers are not supported in generation grammars" },
             { "((b_0 (b_const true)))", "Boolean non-terminals are not supported in generation grammars" },
             { "((n_0 (n_count (c_top))))", "Numerical non-terminals are not supported in generation grammars" },
             { "((c_0 (c_not typo)))", "Feature names are not supported in generation grammars" } })
        expect_error_containing([&] { kr::description_logic::grammar::parse_grammar(grammar, domain, *grammar_repository); }, expected);
    // Policy expressions name features, not nonterminals.
    expect_error_containing([&] { kr::description_logic::adaptors::parse_concept("(c_not c_1)", domain, *repository); }, "cannot reference grammar nonterminals");

    EXPECT_THROW(in_module(projected("(q_atomic_state \"at\" (X X))")), kr::InvalidExpressionError);
    EXPECT_THROW(in_module(projected("(q_project (missing) (q_concept X (c_top)))")), kr::InvalidExpressionError);
    for (const auto& parse : { std::function<void()>([&] { in_module("(c_project missing (q_concept X (c_top)))"); }),
                               std::function<void()>([&] { kr::description_logic::adaptors::parse_role("(r_project X missing (q_role (X Y) (r_universal)))", domain, scope, *policy_repository); }),
                               std::function<void()>([&] { in_module(projected("(q_select_equal X missing (q_concept X (c_top)))")); }) })
    {
        try
        {
            parse();
            FAIL() << "Expected an unknown query column to fail.";
        }
        catch (const kr::InvalidExpressionError& error)
        {
            EXPECT_TRUE(error.diagnostic().location.has_value()) << error.what();
            EXPECT_NE(error.message().find("unknown column label"), std::string::npos) << error.what();
        }
    }
    EXPECT_THROW(in_module(projected("(q_concept X c_0)")), kr::InvalidExpressionError);
    // Generic join errors name the offending column, so a model writing the expression can repair it.
    for (const auto& [expression, message] : urd::Store<urd::sequence<std::pair<std::string, std::string>>> {
             { R"((q_generic_join (X) (X Y) (q_atomic_state "at" (X Y)) (q_concept X (c_top))))", "variable order is missing column `Y`" },
             { R"((q_generic_join (X Y Y) (X Y) (q_atomic_state "at" (X Y)) (q_concept X (c_top))))", "variable order lists column `Y` twice" },
             { R"((q_generic_join (X Y) (X Z) (q_atomic_state "at" (X Y)) (q_concept X (c_top))))", "output order lists column `Z`, which no input has" } })
    {
        try
        {
            in_module(projected(expression));
            FAIL() << "Expected an invalid generic join order to fail: " << expression;
        }
        catch (const kr::InvalidExpressionError& error)
        {
            EXPECT_NE(error.message().find(message), std::string::npos) << error.what();
        }
    }
    EXPECT_THROW(in_module(projected(R"((q_generic_join (X Y) (X Y) (q_atomic_state "at" (X Y))))")),
                 ygg::diagnostics::ParseError);
    EXPECT_THROW(in_module(projected("(q_select_value X \"missing\" (q_concept X (c_top)))")),
                 kr::UndefinedSymbolError);
}

TEST(RunirTests, PolicyQueryFeatureActionRuleRoundTrip)
{
    const auto planning_domain = parse_gripper_domain();
    const auto domain = planning_domain.domain();
    auto repository = std::make_shared<kr::policy::Repository>(planning_domain.repository());
    const auto description = R"((:module
      (:symbol query_actions)
      (:arguments (:concept rooms))
      (:registers (:concept saved))
      (:entry start)
      (:memory start done)
      (:features
        (:relation (:symbol moves) (:expression
          (q_project (to from) (q_join
            (q_concept from (c_argument rooms))
            (q_concept to (c_register saved))))))
        (:relation (:symbol paths) (:expression
          (q_role (from to) (r_transitive_closure
            (r_project A B (q_atomic_state "at" (A B)))))))
        (:relation (:symbol exists) (:expression (q_project () (q_concept X (c_top)))))
      )
      (:rules
        (:rule (:symbol move) (:expression (:source-memory start) (:target-memory done)
          (:action (:conditions) (:action "move") (:relation moves) (:effects)))))
    ))";
    const auto module_ = kr::policy::parse_module(description, domain, *repository);
    ASSERT_EQ(module_.relation_features().size(), 3);
    // A relation feature's query: its relational concrete feature's (the variant's third alternative).
    const auto query_of = [](auto feature) { return std::get<2>(feature.variant()).query(); };
    const auto by_symbol = [&](std::string_view symbol)
    { return *std::ranges::find_if(module_.relation_features(), [&](auto feature) { return feature.symbol() == symbol; }); };
    const auto query_feature = by_symbol("moves");
    const auto columns = kr::relational::expression::columns_of(query_of(query_feature));
    ASSERT_EQ(columns.size(), 2);
    EXPECT_EQ(columns[0].name(), "to");
    EXPECT_EQ(columns[1].name(), "from");
    EXPECT_TRUE(kr::relational::expression::schema_of(query_of(by_symbol("exists"))).empty());
    // An input counts 1: moves 4, paths 1, exists 2.
    EXPECT_EQ(kr::policy::syntactic_complexity(module_), 7);

    ASSERT_EQ(module_.memory_transitions().size(), 1);
    ASSERT_EQ(module_.memory_transitions().front().size(), 1);
    std::visit(
        [&](auto rule)
        {
            using R = std::remove_cvref_t<decltype(rule)>;
            if constexpr (std::same_as<R, kr::policy::RuleView<kr::policy::ActionTag>>)
            {
                EXPECT_EQ(rule.action_name(), "move");
                EXPECT_EQ(rule.feature(), query_feature);
                EXPECT_TRUE(rule.conditions().empty());
                EXPECT_TRUE(rule.effects().empty());
            }
            else
                ADD_FAILURE() << "Expected an action rule.";
        },
        module_.memory_transitions().front().front().variant());

    const auto formatted = fmt::format("{}", module_);
    EXPECT_NE(formatted.find("(:relation moves)"), std::string::npos);
    const auto reparsed = kr::policy::parse_module(formatted, domain, *repository);
    EXPECT_EQ(reparsed, module_);
    EXPECT_EQ(fmt::format("{}", reparsed), formatted);
}

TEST(RunirTests, PolicyQueryActionRuleRejectsInvalidReferencesAndArity)
{
    const auto planning_domain = parse_gripper_domain();
    const auto domain = planning_domain.domain();
    auto repository = std::make_shared<kr::policy::Repository>(planning_domain.repository());
    const auto parse = [&](const std::string& action, const std::string& query, const std::string& features)
    {
        return kr::policy::parse_module("(:module (:symbol test) (:arguments) (:registers) (:entry start) (:memory start done) (:features " + features
                                                 + ") (:rules (:rule (:symbol step) (:expression (:source-memory start) (:target-memory done) "
                                                   "(:action (:conditions) (:action \""
                                                 + action + "\") (:relation " + query + ") (:effects))))))",
                                             domain,
                                             *repository);
    };
    const auto binary = std::string(R"((:relation (:symbol Q) (:expression (q_role (X Y) (r_universal)))))");
    try
    {
        parse("missing", "Q", binary);
        FAIL() << "Expected an action missing from the domain to be rejected.";
    }
    catch (const kr::UndefinedSymbolError& error)
    {
        EXPECT_EQ(error.message(), fmt::format("Undefined action in domain '{}': missing", domain.name().str()));
        EXPECT_TRUE(error.diagnostic().location.has_value()) << error.what();
    }
    EXPECT_THROW(parse("move", "(q_role (X Y) (r_universal))", ""), ygg::diagnostics::ParseError);
    EXPECT_THROW(parse("move", "missing", binary), kr::UndefinedSymbolError);
    EXPECT_THROW(parse("move", "Q", "(:relation (:symbol Q) (:expression (c_top)))"), kr::ArityMismatchError);
    EXPECT_THROW(parse("move", "Q", "(:relation (:symbol Q) (:expression (q_concept X (c_top))))"), kr::ArityMismatchError);
    EXPECT_THROW(parse("move", "Q", "(:relation (:symbol Q) (:expression (q_project () (q_concept X (c_top)))))"), kr::ArityMismatchError);
    EXPECT_THROW(parse("move", "Q", binary + " (:relation (:symbol Q) (:expression (c_top)))"), kr::DuplicateDefinitionError);
    EXPECT_THROW(parse("move", "Q", "(:relation (:symbol Q) (:expression (q_role (X X) (r_universal))))"), kr::InvalidExpressionError);
    EXPECT_THROW(parse("move", "Q", "(:relation (:symbol Q) (:expression (q_project (X absent) (q_role (X Y) (r_universal)))))"), kr::InvalidExpressionError);
}

TEST(RunirTests, PolicyQueryActionRuleUsesNormalizedActionArity)
{
    const auto planning_domain = tyr::formalism::Parser(std::string(R"((define (domain witness)
          (:requirements :strips :existential-preconditions)
          (:predicates (edge ?x ?y) (done ?x))
          (:action mark
            :parameters (?x)
            :precondition (exists (?w) (edge ?x ?w))
            :effect (done ?x))))"),
                                                        std::nullopt)
                                     .domain();
    const auto domain = planning_domain.domain();
    ASSERT_EQ(domain.actions().size(), 1);
    EXPECT_EQ(domain.actions().front().arity(), 2);
    auto repository = std::make_shared<kr::policy::Repository>(planning_domain.repository());
    const auto parse = [&](const std::string& query)
    {
        return kr::policy::parse_module("(:module (:symbol witness) (:arguments) (:registers) (:entry start) (:memory start done) "
                                             "(:features (:relation (:symbol Q) (:expression "
                                                 + query
                                                 + "))) "
                                                   "(:rules (:rule (:symbol mark) (:expression (:source-memory start) (:target-memory done) "
                                                   "(:action (:conditions) (:action \"mark\") (:relation Q) (:effects))))))",
                                             domain,
                                             *repository);
    };
    EXPECT_NO_THROW(parse("(q_atomic_state \"edge\" (X W))"));
    EXPECT_THROW(parse("(q_concept X (c_top))"), kr::ArityMismatchError);
}

namespace
{

/// An indexical module (docs/concept-policies.rst): a concept rule, x-conditions, x-effects and reset pairs.
std::string indexical_module()
{
    return R"((:module
  (:symbol visit)
  (:arguments)
  (:registers (:concept saved) (:role pair))
  (:entry start)
  (:memory start done)
  (:features
    (:relation (:symbol all) (:expression (c_top)))
    (:relation (:symbol selected) (:expression (c_register saved)))
    (:relation (:symbol empty) (:expression (c_bot)))
    (:relation (:symbol edge) (:expression (r_register pair)))
    (:boolean (:symbol ready) (:expression (b_nonempty (q_concept X (c_top)))))
    (:numerical (:symbol size) (:expression (n_count (c_top))))
    (:relation (:symbol choices) (:expression (q_concept X (c_register saved)))))
  (:rules
    (:rule (:symbol select) (:expression (:source-memory start) (:target-memory start)
      (:load (:conditions) (:relation all) (:register (:concept saved)) (:effects (positive ready)))
      (:load (:conditions) (:relation edge) (:register (:role pair)))))
    (:rule (:symbol move) (:expression (:source-memory start) (:target-memory done)
      (:crule (:action "move") (:arguments from to)
        (:conditions (positive ready) (greater_zero size))
        (:xconditions (belongs (:argument from) (:relation all))
                      (not-belongs (:register (:concept saved)) (:relation empty)))
        (:xeffects (exit (:argument from) (:relation selected)))
        (:effects (unchanged size))))))
  (:reset-spo (:prec all selected) (:prec selected empty))
))";
}

std::string replaced(std::string value, const std::string& from, const std::string& to)
{
    const auto pos = value.find(from);
    if (pos == std::string::npos)
        throw std::logic_error("Missing test replacement.");
    value.replace(pos, from.size(), to);
    return value;
}

}  // namespace

TEST(RunirTests, PolicyIndexicalParserRoundTripAndValidation)
{
    const auto planning = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto repository = std::make_shared<kr::policy::Repository>(planning.repository());
    const auto parse = [&](const std::string& text) { return kr::policy::parse_module(text, planning.domain(), *repository); };
    const auto module = parse(indexical_module());
    EXPECT_TRUE(module.indexical());
    ASSERT_EQ(module.memory_transitions().size(), 2);
    EXPECT_EQ(module.memory_transitions().front().size(), 2);
    // The reset pairs are closed transitively: all before selected before empty.
    EXPECT_EQ(module.reset_pairs().size(), 3);
    const auto rendered = fmt::format("{}", module);
    EXPECT_EQ(parse(rendered), module);
    EXPECT_NE(rendered.find(":reset-spo"), std::string::npos);

    // Without :reset-spo a module is not indexical, a concept rule in it still parses.
    const auto plain = parse(replaced(indexical_module(), "(:reset-spo (:prec all selected) (:prec selected empty))", ""));
    EXPECT_FALSE(plain.indexical());
    EXPECT_EQ(plain.reset_pairs().size(), 0);
    EXPECT_EQ(fmt::format("{}", plain).find(":reset-spo"), std::string::npos);

    for (const auto& invalid : { replaced(indexical_module(), "(:prec selected empty)", "(:prec selected all)"),
                                 replaced(indexical_module(), "(:prec selected empty)", "(:prec all all)"),
                                 replaced(indexical_module(), "(:prec selected empty)", "(:prec selected size)"),
                                 replaced(indexical_module(), "(:arguments from to)", "(:arguments from from)"),
                                 replaced(indexical_module(), "(:arguments from to)", "(:arguments from)"),
                                 replaced(indexical_module(), "(:argument from)", "(:argument absent)"),
                                 replaced(indexical_module(), "(:register (:concept saved)) (:relation empty)", "(:register (:concept absent)) (:relation empty)"),
                                 replaced(indexical_module(), "(:relation all))\n                      ", "(:relation size))\n                      ") })
    {
        try
        {
            parse(invalid);
            FAIL() << "Expected invalid indexical input to fail:\n" << invalid;
        }
        catch (const ygg::diagnostics::SemanticError& error)
        {
            EXPECT_TRUE(error.diagnostic().location.has_value()) << error.what();
        }
    }
}

}  // namespace runir::tests
