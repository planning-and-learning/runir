// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"

#include <concepts>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <optional>
#include <runir/kr/relational/syntax/query_repository.hpp>
#include <runir/kr/dl/syntax/grammar/constructor_repository.hpp>
#include <runir/kr/dl/syntax/grammar/parser.hpp>
#include <runir/kr/dl/syntax/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/formatter.hpp>
#include <runir/kr/errors.hpp>
#include <runir/kr/features/dl/syntax/parser.hpp>
#include <runir/kr/policy/syntax/parser.hpp>
#include <runir/kr/policy/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/policy/syntax/syntactic_complexity.hpp>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <tyr/formalism/planning/parser.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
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
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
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
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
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
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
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
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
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
    auto repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto grammar_repository = std::make_shared<kr::dl::grammar::ConstructorRepository>(planning_domain.repository());

    const urd::Store<urd::sequence<std::string>> expressions { R"((n_count (q_project () (q_atomic_state "at" (X Y)))))",
                                                               R"((n_count (q_atomic_goal "at" false (X Y))))",
                                                               R"((n_count (q_join (q_rename (X) (q_concept a (c_top))) (q_concept Y (c_top)))))",
                                                               R"((n_count (q_union (q_concept X (c_top)) (q_concept X (c_bot)))))",
                                                               R"((n_count (q_difference (q_concept X (c_top)) (q_concept X (c_bot)))))",
                                                               R"((n_count (c_project Y (q_atomic_state "at" (X Y)))))",
                                                               R"((n_count (r_project Y X (q_atomic_state "at" (X Y)))))",
                                                               R"((n_count (q_generic_join (X Y) (Y X) (q_atomic_state "at" (X Y)) (q_concept X (c_top)))))",
                                                               R"((n_count (q_empty (X Y))))" };
    for (const auto& expression : expressions)
    {
        const auto parsed = kr::features::dl::parse_numerical(expression, domain, *repository);
        const auto formatted = fmt::format("{}", parsed);
        EXPECT_EQ(kr::features::dl::parse_numerical(formatted, domain, *repository), parsed);
        expect_error_containing([&] { kr::dl::grammar::parse_grammar("((n_0 " + expression + "))", domain, *grammar_repository); },
                                "Relational expressions are not supported in generation grammars");
    }

    const auto boolean = kr::features::dl::parse_boolean("(b_nonempty (q_select_equal X Y (q_role (X Y) (r_identity (c_top)))))", domain, *repository);
    EXPECT_EQ(kr::features::dl::parse_boolean(fmt::format("{}", boolean), domain, *repository), boolean);
    expect_error_containing([&] { kr::dl::grammar::parse_grammar("((b_0 (b_nonempty (q_concept X (c_top)))))", domain, *grammar_repository); },
                            "Relational expressions are not supported in generation grammars");

    for (const auto* grammar : { R"(((c_0 (c_project X (q_atomic_state "at" (X Y))))))", R"(((r_0 (r_project X Y (q_atomic_state "at" (X Y))))))" })
        expect_error_containing([&] { kr::dl::grammar::parse_grammar(grammar, domain, *grammar_repository); },
                                "Relational expressions are not supported in generation grammars");

    // Generation grammars accept only what generation enumerates.
    for (const auto& [grammar, expected] : urd::Store<urd::sequence<std::pair<std::string, std::string>>> {
             { "((c_0 (c_register 0)))", "Registers are not supported in generation grammars" },
             { "((b_0 (b_argument 0)))", "Arguments are not supported in generation grammars" },
             { "((b_0 (b_and (b_nonempty (c_top)) (b_nonempty (c_bot)))))", "Boolean comparisons and connectives are not supported in generation grammars" },
             { "((b_0 (n_lt (n_count (c_top)) (n_count (c_bot)))))", "Boolean comparisons and connectives are not supported in generation grammars" },
             { "((b_0 (b_const true)))", "Boolean constants are not supported in generation grammars" },
             { "((n_0 (n_add (n_count (c_top)) (n_const 1))))", "Arithmetic expressions are not supported in generation grammars" },
             { "((c_0 (c_not typo)))", "Feature names are not supported in generation grammars" } })
        expect_error_containing([&] { kr::dl::grammar::parse_grammar(grammar, domain, *grammar_repository); }, expected);
    // Policy expressions name features, not nonterminals; q_head needs a module's :datalog section.
    expect_error_containing([&] { kr::features::dl::parse_numerical("(n_count c_1)", domain, *repository); }, "cannot reference grammar nonterminals");
    expect_error_containing([&] { kr::features::dl::parse_numerical("(n_count (q_head r (x)))", domain, *repository); }, "q_head is not supported");

    EXPECT_THROW(kr::features::dl::parse_numerical("(n_count (q_atomic_state \"at\" (X X)))", domain, *repository), kr::InvalidExpressionError);
    EXPECT_THROW(kr::features::dl::parse_numerical("(n_count (q_project (missing) (q_concept X (c_top))))", domain, *repository), kr::InvalidExpressionError);
    for (const auto& expression : { "(n_count (c_project missing (q_concept X (c_top))))",
                                    "(n_count (r_project X missing (q_role (X Y) (r_universal))))",
                                    "(n_count (q_select_equal X missing (q_concept X (c_top))))" })
    {
        try
        {
            kr::features::dl::parse_numerical(expression, domain, *repository);
            FAIL() << "Expected an unknown query column to fail.";
        }
        catch (const kr::InvalidExpressionError& error)
        {
            EXPECT_TRUE(error.diagnostic().location.has_value()) << error.what();
            EXPECT_NE(error.message().find("unknown column label"), std::string::npos) << error.what();
        }
    }
    EXPECT_THROW(kr::features::dl::parse_numerical("(n_count (q_concept X c_0))", domain, *repository), kr::InvalidExpressionError);
    // Generic join errors name the offending column, so a model writing the expression can repair it.
    for (const auto& [expression, message] : urd::Store<urd::sequence<std::pair<std::string, std::string>>> {
             { R"((n_count (q_generic_join (X) (X Y) (q_atomic_state "at" (X Y)) (q_concept X (c_top)))))", "variable order is missing column `Y`" },
             { R"((n_count (q_generic_join (X Y Y) (X Y) (q_atomic_state "at" (X Y)) (q_concept X (c_top)))))", "variable order lists column `Y` twice" },
             { R"((n_count (q_generic_join (X Y) (X Z) (q_atomic_state "at" (X Y)) (q_concept X (c_top)))))",
               "output order lists column `Z`, which no input has" } })
    {
        try
        {
            kr::features::dl::parse_numerical(expression, domain, *repository);
            FAIL() << "Expected an invalid generic join order to fail: " << expression;
        }
        catch (const kr::InvalidExpressionError& error)
        {
            EXPECT_NE(error.message().find(message), std::string::npos) << error.what();
        }
    }
    EXPECT_THROW(kr::features::dl::parse_numerical(R"((n_count (q_generic_join (X Y) (X Y) (q_atomic_state "at" (X Y)))))", domain, *repository),
                 ygg::diagnostics::ParseError);
    EXPECT_THROW(kr::features::dl::parse_numerical("(n_count (q_select_value X \"missing\" (q_concept X (c_top))))", domain, *repository),
                 kr::UndefinedSymbolError);
}

TEST(RunirTests, SearchEdgesRejectClosuresAndSearches)
{
    const auto planning_domain = parse_gripper_domain();
    const auto domain = planning_domain.domain();
    auto repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    const auto parse = [&](const std::string& expression) { return kr::features::dl::parse_numerical(expression, domain, *repository); };
    const auto* const message = "no transitive closure or n_distance in the edges of n_distance";

    // Closures and searches are fine outside the edges of a search: sources and targets are evaluated once per state like
    // any feature.
    for (const auto* expression :
         { R"((n_count (c_some (r_transitive_closure (r_atomic_state "at")) (c_top))))",
           R"((n_add (n_distance (c_top) (r_atomic_state "at") (c_top)) (n_count (c_some (r_reflexive_transitive_closure (r_atomic_state "at")) (c_top)))))",
           R"((n_distance (c_top) (r_restriction (r_inverse (r_atomic_state "at")) (c_top)) (c_top)))",
           R"((n_distance (c_some (r_transitive_closure (r_atomic_state "at")) (c_top)) (r_atomic_state "at") (c_top)))" })
    {
        SCOPED_TRACE(expression);
        EXPECT_NO_THROW(parse(expression));
    }

    for (const auto* expression :
         { R"((n_distance (c_top) (r_transitive_closure (r_atomic_state "at")) (c_top)))",
           R"((n_distance (c_top) (r_restriction (r_inverse (r_reflexive_transitive_closure (r_atomic_state "at"))) (c_top)) (c_top)))",
           R"((n_distance (q_concept X (c_top)) (q_role (X Y) (r_transitive_closure (r_atomic_state "at"))) (q_concept Y (c_top))))",
           R"((n_distance (c_top) (r_restriction (r_atomic_state "at") (c_some (r_transitive_closure (r_atomic_state "at")) (c_top))) (c_top)))" })
    {
        SCOPED_TRACE(expression);
        expect_error_containing([&] { parse(expression); }, message);
    }
}

TEST(RunirTests, PolicyQueryFeatureActionRuleRoundTrip)
{
    const auto planning_domain = parse_gripper_domain();
    const auto domain = planning_domain.domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto description = R"((:module
      (:symbol query_actions)
      (:arguments (:concept rooms))
      (:registers (:concept saved))
      (:entry start)
      (:memory start done)
      (:features
        (:query (:symbol moves) (:expression
          (q_project (to from) (q_join
            (q_concept from (c_argument rooms))
            (q_concept to (c_register saved))))))
        (:query (:symbol paths) (:expression
          (q_role (from to) (r_transitive_closure
            (r_project A B (q_atomic_state "at" (A B)))))))
        (:query (:symbol exists) (:expression (q_project () (q_concept X (c_top)))))
      )
      (:rules
        (:rule (:symbol move) (:expression (:source-memory start) (:target-memory done)
          (:action (:conditions) (:action "move") (:query moves) (:effects)))))
    ))";
    const auto module_ = kr::policy::parse_module(description, domain, *repository);
    ASSERT_EQ(module_.query_features().size(), 3);
    const auto query_feature = module_.query_features().front();
    EXPECT_EQ(std::visit([](auto concrete) { return concrete.symbol(); }, query_feature.variant()), "moves");
    const auto columns = columns_of(std::visit([](auto concrete) { return concrete.feature(); }, query_feature.variant()));
    ASSERT_EQ(columns.size(), 2);
    EXPECT_EQ(columns[0].name(), "to");
    EXPECT_EQ(columns[1].name(), "from");
    EXPECT_TRUE(schema_of(std::visit([](auto concrete) { return concrete.feature(); }, module_.query_features().back().variant())).empty());
    EXPECT_EQ(kr::policy::syntactic_complexity(module_), 13);

    ASSERT_EQ(module_.memory_transitions().size(), 1);
    ASSERT_EQ(module_.memory_transitions().front().size(), 1);
    std::visit(
        [&](auto rule)
        {
            using R = std::remove_cvref_t<decltype(rule)>;
            if constexpr (std::same_as<R, kr::policy::RuleView<kr::policy::ActionTag>>)
            {
                EXPECT_EQ(rule.action_name(), "move");
                EXPECT_EQ(rule.query_feature(), query_feature);
                EXPECT_TRUE(rule.conditions().empty());
                EXPECT_TRUE(rule.effects().empty());
            }
            else
                ADD_FAILURE() << "Expected an action rule.";
        },
        module_.memory_transitions().front().front().variant());

    const auto formatted = fmt::format("{}", module_);
    EXPECT_NE(formatted.find("(:query moves)"), std::string::npos);
    const auto reparsed = kr::policy::parse_module(formatted, domain, *repository);
    EXPECT_EQ(reparsed, module_);
    EXPECT_EQ(fmt::format("{}", reparsed), formatted);
}

TEST(RunirTests, PolicyQueryActionRuleRejectsInvalidReferencesAndArity)
{
    const auto planning_domain = parse_gripper_domain();
    const auto domain = planning_domain.domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto parse = [&](const std::string& action, const std::string& query, const std::string& features)
    {
        return kr::policy::parse_module("(:module (:symbol test) (:arguments) (:registers) (:entry start) (:memory start done) (:features " + features
                                                 + ") (:rules (:rule (:symbol step) (:expression (:source-memory start) (:target-memory done) "
                                                   "(:action (:conditions) (:action \""
                                                 + action + "\") (:query " + query + ") (:effects))))))",
                                             domain,
                                             *repository);
    };
    const auto binary = std::string(R"((:query (:symbol Q) (:expression (q_role (X Y) (r_universal)))))");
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
    EXPECT_THROW(parse("move", "Q", "(:concept (:symbol Q) (:expression (c_top)))"), kr::UndefinedSymbolError);
    EXPECT_THROW(parse("move", "Q", "(:query (:symbol Q) (:expression (q_concept X (c_top))))"), kr::ArityMismatchError);
    EXPECT_THROW(parse("move", "Q", "(:query (:symbol Q) (:expression (q_project () (q_concept X (c_top)))))"), kr::ArityMismatchError);
    EXPECT_THROW(parse("move", "Q", binary + " (:concept (:symbol Q) (:expression (c_top)))"), kr::DuplicateDefinitionError);
    EXPECT_THROW(parse("move", "Q", "(:query (:symbol Q) (:expression (q_role (X X) (r_universal))))"), kr::InvalidExpressionError);
    EXPECT_THROW(parse("move", "Q", "(:query (:symbol Q) (:expression (q_project (X absent) (q_role (X Y) (r_universal)))))"), kr::InvalidExpressionError);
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
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto parse = [&](const std::string& query)
    {
        return kr::policy::parse_module("(:module (:symbol witness) (:arguments) (:registers) (:entry start) (:memory start done) "
                                             "(:features (:query (:symbol Q) (:expression "
                                                 + query
                                                 + "))) "
                                                   "(:rules (:rule (:symbol mark) (:expression (:source-memory start) (:target-memory done) "
                                                   "(:action (:conditions) (:action \"mark\") (:query Q) (:effects))))))",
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
    (:concept (:symbol all) (:expression (c_top)))
    (:concept (:symbol selected) (:expression (c_register saved)))
    (:concept (:symbol empty) (:expression (c_bot)))
    (:role (:symbol edge) (:expression (r_register pair)))
    (:boolean (:symbol ready) (:expression (b_nonempty (q_concept X (c_top)))))
    (:numerical (:symbol size) (:expression (n_count (c_top))))
    (:query (:symbol choices) (:expression (q_concept X (c_register saved)))))
  (:rules
    (:rule (:symbol select) (:expression (:source-memory start) (:target-memory start)
      (:load (:conditions) (:concept all) (:register (:concept saved)) (:effects (positive ready)))
      (:load (:conditions) (:role edge) (:register (:role pair)))))
    (:rule (:symbol move) (:expression (:source-memory start) (:target-memory done)
      (:crule (:action "move") (:arguments from to)
        (:conditions (positive ready) (greater_zero size))
        (:xconditions (belongs (:argument from) (:concept all))
                      (not-belongs (:register (:concept saved)) (:concept empty)))
        (:xeffects (exit (:argument from) (:concept selected)))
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
    auto constructors = std::make_shared<kr::dl::ConstructorRepository>(planning.repository());
    auto repository = std::make_shared<kr::policy::Repository>(constructors);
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
                                 replaced(indexical_module(), "(:register (:concept saved)) (:concept empty)", "(:register (:concept absent)) (:concept empty)"),
                                 replaced(indexical_module(), "(:concept all))\n                      ", "(:concept size))\n                      ") })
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
