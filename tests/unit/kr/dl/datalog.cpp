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
#include <runir/kr/dl/repository.hpp>
#include <runir/kr/dl/semantics/builder.hpp>
#include <runir/kr/dl/semantics/evaluation.hpp>
#include <runir/kr/dl/semantics/evaluation_storage.hpp>
#include <runir/kr/dl/semantics/incremental/delta.hpp>
#include <runir/kr/dl/semantics/incremental/evaluation.hpp>
#include <runir/kr/dl/semantics/interning.hpp>
#include <runir/kr/dl/semantics/state_evaluation_context.hpp>
#include <runir/kr/domain_context.hpp>
#include <runir/kr/errors.hpp>
#include <runir/kr/ps/base/dl/parser.hpp>
#include <runir/kr/ps/base/repository.hpp>
#include <runir/kr/ps/ext/dl/parser.hpp>
#include <runir/kr/ps/ext/formatter.hpp>
#include <runir/kr/ps/ext/module_view.hpp>
#include <runir/kr/ps/ext/repository.hpp>
#include <runir/kr/ps/feature_view.hpp>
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

auto query_search_context()
{
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../support/data/kr/dl/query";
    return make_lifted_context(directory / "domain.pddl", directory / "task.pddl");
}

/// Rules over the fixture: reachability from the markers along edges, the out-degree of reached objects, the reached
/// objects without a marker, and the first object of the triples that hold and are goals.
constexpr auto heads_text = R"(
(:module (:symbol entry) (:arguments) (:registers) (:entry m0) (:memory m0)
  (:datalog
    (:rule (reach ?x) (marker ?x))
    (:rule (reach ?y) (reach ?x) (edge ?x ?y))
    (:rule (degree ?x ?n) (reach ?x) (count ?n ((edge ?x ?y))))
    (:rule (unmarked ?x) (reach ?x) (not (marker ?x)))
    (:rule (achieved ?x) (triple ?x ?y ?z) (goal triple ?x ?y ?z)))
  (:features
    (:numerical (:symbol reached) (:expression (n_count (q_head reach (x)))))
    (:numerical (:symbol degrees) (:expression (n_count (q_head degree (x n)))))
    (:numerical (:symbol plain) (:expression (n_count (q_head unmarked (x)))))
    (:numerical (:symbol total) (:expression (n_add reached plain)))
    (:boolean (:symbol done) (:expression (b_nonempty (q_head achieved (x))))))
  (:rules))
)";

/// The expression of a module feature.
template<typename Feature>
auto expression_of(Feature feature)
{
    return std::visit([](auto concrete) { return concrete.feature(); }, feature.variant());
}

template<typename Module, typename Context>
urd::Store<urd::sequence<int64_t>> values(Module module_, Context& context)
{
    auto result = urd::Store<urd::sequence<int64_t>>();
    for (const auto feature : module_.template features<kr::dl::NumericalTag>())
        result.push_back(static_cast<int64_t>(kr::dl::semantics::evaluate<tyr::LiftedTag>(expression_of(feature), context).value()));
    for (const auto feature : module_.template features<kr::dl::BooleanTag>())
        result.push_back(static_cast<int64_t>(kr::dl::semantics::evaluate<tyr::LiftedTag>(expression_of(feature), context).value()));
    return result;
}

}  // namespace

TEST(RunirTests, DatalogHeadFeaturesPrintAsTheyAreWritten)
{
    // A feature that reads a head whole is printed as (:head h), so that the printed module parses into the same one.
    const auto module_text = std::string(R"(
(:module (:symbol entry) (:arguments) (:registers) (:entry m0) (:memory m0)
  (:datalog
    (:rule (next ?y) (start ?x) (edge ?x ?y))
    (:rule (pair ?x ?y) (next ?x) (next ?y))
    (:rule (any-next) (next ?x))
    (:rule (next-count ?n) (count ?n ((next ?x)))))
  (:features
    (:concept (:symbol start) (:expression (c_atomic_state "marker")))
    (:concept (:symbol reachable) (:head next))
    (:role (:symbol paired) (:head pair))
    (:boolean (:symbol moves) (:head any-next))
    (:numerical (:symbol moved) (:head next-count))
    (:query (:symbol pairs) (:expression (q_head pair (x y)))))
  (:rules))
)");
    const auto search = query_search_context();
    const auto domain_context = kr::DomainContext::create(search->task->domain());
    const auto domain = search->task->domain().domain();
    const auto module_ = kr::ps::ext::dl::parse_module(module_text, domain, *domain_context->ext_repository);
    const auto printed = fmt::format("{}", module_);
    for (const auto* head : { "(:head next)", "(:head pair)", "(:head any-next)", "(:head next-count)" })
        EXPECT_NE(printed.find(head), std::string::npos) << head << " in\n" << printed;
    EXPECT_NE(printed.find("(q_head pair (x y))"), std::string::npos) << printed;
    const auto reparsed = kr::ps::ext::dl::parse_module(printed, domain, *domain_context->ext_repository);
    EXPECT_EQ(fmt::format("{}", reparsed), printed);
}

TEST(RunirTests, DatalogRejectsInvalidPrograms)
{
    const auto search = query_search_context();
    const auto domain = search->task->domain().domain();
    const auto parse = [&](const std::string& datalog, const std::string& features)
    {
        const auto domain_context = kr::DomainContext::create(search->task->domain());
        return kr::ps::ext::dl::parse_module("(:module (:symbol m) (:arguments) (:registers) (:entry m0) (:memory m0) (:datalog " + datalog + ") (:features "
                                                 + features + ") (:rules))",
                                             domain,
                                             *domain_context->ext_repository);
    };
    const auto read = std::string("(:numerical (:symbol f) (:expression (n_count (q_head r (x)))))");
    EXPECT_THROW(parse("(:rule (r ?x) (unknown ?x))", read), kr::UndefinedSymbolError);
    EXPECT_THROW(parse("(:rule (r ?x) (edge ?x))", read), kr::ArityMismatchError);
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?y))", read), kr::InvalidExpressionError);  // unsafe
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x)) (:rule (r ?x ?y) (edge ?x ?y))", read), kr::ArityMismatchError);
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x))", "(:numerical (:symbol f) (:expression (n_count (q_head r (x y)))))"), kr::InvalidExpressionError);
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x))", "(:numerical (:symbol r) (:expression (n_count (q_head r (x)))))"), kr::DuplicateDefinitionError);
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x))",
                       "(:numerical (:symbol f) (:expression (n_add g (n_const 1)))) (:numerical (:symbol g) (:expression (n_add f (n_const 1))))"),
                 kr::InvalidExpressionError);  // cycle
    // Syntax the grammar rejects: a nested aggregate, a negation without an atom, a count with a value variable.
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
    EXPECT_THROW(parse("(:rule (r ?x) (marker ?x))", "(:role (:symbol f) (:head r))"), kr::InvalidExpressionError);
    EXPECT_THROW(parse("(:rule (r ?x ?y) (edge ?x ?y))", "(:concept (:symbol f) (:head r))"), kr::InvalidExpressionError);
    EXPECT_NO_THROW(parse("(:rule (r) (marker ?x)) (:rule (n (min 1)) (r))", "(:boolean (:symbol f) (:head r)) (:numerical (:symbol g) (:head n))"));
    // Sketches have no :datalog section, so q_head and feature names are not supported there.
    const auto domain_context = kr::DomainContext::create(search->task->domain());
    EXPECT_THROW(kr::ps::base::dl::parse_sketch("(:sketch (:features " + read + ") (:rules))", domain, *domain_context->base_repository),
                 kr::InvalidExpressionError);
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
    if constexpr (std::same_as<Category, kr::dl::ConceptTag>)
    {
        for (const auto element : value.indices())
            result.push_back(std::to_string(element.value));
    }
    else if constexpr (std::same_as<Category, kr::dl::RoleTag>)
    {
        for (const auto [source, target] : value.indices())
            result.push_back(std::to_string(source.value) + "," + std::to_string(target.value));
    }
    else if constexpr (std::same_as<Category, kr::dl::BooleanTag> || std::same_as<Category, kr::dl::NumericalTag>)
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
