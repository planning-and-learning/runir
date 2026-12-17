// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"
#include "planning_fixtures.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <gtest/gtest.h>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/features/semantics/value_builder.hpp>
#include <runir/kr/description_logic/semantics/evaluation.hpp>
#include <runir/kr/description_logic/semantics/evaluation_storage.hpp>
#include <runir/kr/description_logic/semantics/incremental/evaluation.hpp>
#include <runir/kr/description_logic/semantics/state_evaluation_context.hpp>
#include <runir/kr/domain_context.hpp>
#include <runir/kr/errors.hpp>
#include <runir/kr/policy/syntax/parser.hpp>
#include <runir/kr/policy/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/module_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/features/syntax/feature_view.hpp>
#include <string>
#include <tyr/planning/successors/successor_generator.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/values/std_set.hpp>
#include <urd/store.hpp>
#include <yggdrasil/serialization/json.hpp>

namespace runir::tests
{
namespace
{

using GroundContext = kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>;

struct WrongKindContext : GroundContext
{
    [[nodiscard]] kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag> child_context() const;
};

static_assert(kr::description_logic::semantics::StateEvaluationContextConcept<GroundContext, tyr::GroundTag>);
static_assert(!kr::description_logic::semantics::StateEvaluationContextConcept<WrongKindContext, tyr::GroundTag>);

auto query_search_context()
{
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/description_logic/query";
    return make_lifted_context(directory / "domain.pddl", directory / "task.pddl");
}

/// The expression of a module feature.
template<typename Feature>
auto expression_of(Feature feature)
{
    return std::visit([](auto concrete) { return concrete.expression(); }, feature.variant());
}

template<typename Module, typename Context>
urd::Store<urd::sequence<int64_t>> values(Module module_, Context& context)
{
    auto result = urd::Store<urd::sequence<int64_t>>();
    for (const auto feature : module_.template features<runir::kr::features::NumericalTag>())
        result.push_back(static_cast<int64_t>(kr::description_logic::semantics::evaluate<tyr::LiftedTag>(expression_of(feature), context).value()));
    for (const auto feature : module_.template features<runir::kr::features::BooleanTag>())
        result.push_back(static_cast<int64_t>(kr::description_logic::semantics::evaluate<tyr::LiftedTag>(expression_of(feature), context).value()));
    return result;
}

}  // namespace

TEST(RunirTests, DatalogHeadFeaturesPrintAsTheyAreWritten)
{
    // A feature that reads a head is printed as (:head h), and a DL expression that reads it by its name, so that the
    // printed module parses into the same one.
    const auto module_text = std::string(R"(
(:module (:symbol entry) (:arguments) (:registers) (:entry m0) (:memory m0)
  (:datalog
    (:rule (next ?y) (start ?x) (edge ?x ?y))
    (:rule (pair ?x ?y) (next ?x) (next ?y))
    (:rule (any-next) (next ?x))
    (:rule (next-count ?n) (count ?n ((next ?x)))))
  (:features
    (:relation (:symbol start) (:expression (c_atomic_state "marker")))
    (:relation (:symbol reachable) (:head next))
    (:relation (:symbol paired) (:head pair))
    (:boolean (:symbol moves) (:head any-next))
    (:numerical (:symbol moved) (:head next-count))
    (:numerical (:symbol pairs) (:expression (n_count paired))))
  (:rules))
)");
    const auto search = query_search_context();
    const auto domain_context = kr::DomainContext::create(search->task->domain());
    const auto domain = search->task->domain().domain();
    const auto module_ = kr::policy::parse_module(module_text, domain, *domain_context->policy_repository);
    const auto printed = fmt::format("{}", module_);
    for (const auto* head : { "(:head next)", "(:head pair)", "(:head any-next)", "(:head next-count)" })
        EXPECT_NE(printed.find(head), std::string::npos) << head << " in\n" << printed;
    EXPECT_NE(printed.find("(n_count paired)"), std::string::npos) << printed;
    const auto reparsed = kr::policy::parse_module(printed, domain, *domain_context->policy_repository);
    EXPECT_EQ(fmt::format("{}", reparsed), printed);
}

TEST(RunirTests, DatalogRejectsInvalidPrograms)
{
    const auto search = query_search_context();
    const auto domain = search->task->domain().domain();
    const auto parse = [&](const std::string& datalog, const std::string& features)
    {
        const auto domain_context = kr::DomainContext::create(search->task->domain());
        return kr::policy::parse_module("(:module (:symbol m) (:arguments) (:registers) (:entry m0) (:memory m0) (:datalog " + datalog + ") (:features "
                                                 + features + ") (:rules))",
                                             domain,
                                             *domain_context->policy_repository);
    };
    const auto read = std::string("(:relation (:symbol rs) (:head r)) (:numerical (:symbol f) (:expression (n_count rs)))");
    EXPECT_THROW(parse("(:rule (r ?x) (unknown ?x))", read), kr::UndefinedSymbolError);
    EXPECT_THROW(parse("(:rule (r ?x) (edge ?x))", read), kr::ArityMismatchError);
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?y))", read), kr::InvalidExpressionError);  // unsafe
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x)) (:rule (r ?x ?y) (edge ?x ?y))", read), kr::ArityMismatchError);
    // A DL expression reads a head of arity 1 as a concept, of arity 2 as a role.
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x))", "(:relation (:symbol rs) (:head r)) (:numerical (:symbol f) (:expression (n_count (c_some rs (c_top)))))"),
                 kr::InvalidExpressionError);
    EXPECT_NO_THROW(parse("(:rule (r ?x ?y) (edge ?x ?y))", "(:relation (:symbol rs) (:head r)) (:numerical (:symbol f) (:expression (n_count (c_some rs (c_top)))))"));
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x))", "(:numerical (:symbol r) (:expression (n_const 1)))"), kr::DuplicateDefinitionError);
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x))",
                       "(:numerical (:symbol f) (:expression (n_add g (n_const 1)))) (:numerical (:symbol g) (:expression (n_add f (n_const 1))))"),
                 kr::InvalidExpressionError);  // cycle
    // Syntax the parser rejects: a nested aggregate, a negation without an atom, a count with a value variable.
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x) (count ?n ((count ?m ((edge ?x ?y))))))", read), ygg::diagnostics::ParseError);
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x) (not))", read), ygg::diagnostics::ParseError);
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x) (count ?n ?v ((edge ?x ?v))))", read), kr::InvalidExpressionError);
    // A section that no feature reads is still checked.
    EXPECT_THROW(parse("(:rule (r ?x) (unknown ?x))", "(:numerical (:symbol f) (:expression (n_const 1)))"), kr::UndefinedSymbolError);
    EXPECT_NO_THROW(parse("(:rule (r ?x) (marker ?x))", read));
    // A Boolean head feature reads a nullary head, a numerical one a unary head.
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x))", "(:boolean (:symbol f) (:head r))"), kr::InvalidExpressionError);
    EXPECT_THROW(parse("(:rule (r ?x ?y) (edge ?x ?y))", "(:numerical (:symbol f) (:head r))"), kr::InvalidExpressionError);
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x))", "(:numerical (:symbol f) (:head s))"), kr::UndefinedSymbolError);
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x))", "(:numerical (:symbol r) (:head r))"), kr::DuplicateDefinitionError);
    // A relation head feature reads a head of any arity.
    EXPECT_NO_THROW(parse("(:rule (r ?x) (marker ?x))", "(:relation (:symbol f) (:head r))"));
    EXPECT_NO_THROW(parse("(:rule (r ?x ?y) (edge ?x ?y))", "(:relation (:symbol f) (:head r))"));
    EXPECT_NO_THROW(parse("(:rule (r ?x ?y ?z) (edge ?x ?y) (edge ?y ?z))", "(:relation (:symbol f) (:head r))"));
    EXPECT_NO_THROW(parse("(:rule (r) (marker ?x)) (:rule (n (min 1)) (r))", "(:boolean (:symbol f) (:head r)) (:numerical (:symbol g) (:head n))"));
}

namespace
{
struct QueryCategory
{
};

/// A denotation as sorted strings: concept members, role pairs, query rows or a Boolean or numerical value.
template<typename Category, typename V>
urd::Store<urd::sequence<std::string>> contents(const V& value)
{
    auto result = urd::Store<urd::sequence<std::string>>();
    if constexpr (std::same_as<Category, kr::description_logic::ConceptTag>)
    {
        for (const auto element : value.indices())
            result.push_back(std::to_string(element.value));
    }
    else if constexpr (std::same_as<Category, kr::description_logic::RoleTag>)
    {
        for (const auto [source, target] : value.indices())
            result.push_back(std::to_string(source.value) + "," + std::to_string(target.value));
    }
    else if constexpr (std::same_as<Category, runir::kr::features::BooleanTag> || std::same_as<Category, runir::kr::features::NumericalTag>)
        result.push_back(std::to_string(value.value()));
    else
    {
        auto rows = urd::Store<urd::set<std::string>, urd::sorted>();
        for (const auto& held : value.rows())
            ygg::with_values(held,
                             [&](const auto& values)
                             {
                                 auto text = std::string();
                                 for (const auto cell : values)
                                     text.append(std::to_string(cell)).push_back(' ');
                                 rows.insert(std::move(text));
                             });
        result.assign(rows.begin(), rows.end());
    }
    return result;
}
}  // namespace

}  // namespace runir::tests
