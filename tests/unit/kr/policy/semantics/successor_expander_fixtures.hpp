// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_TESTS_EXT_SUCCESSOR_EXPANDER_FIXTURES_HPP_
#define RUNIR_TESTS_EXT_SUCCESSOR_EXPANDER_FIXTURES_HPP_

#include "fixtures.hpp"
#include "kr/policy/module_fixtures.hpp"
#include "planning_fixtures.hpp"
#include "record_copy.hpp"
#include "state_builders.hpp"
#include "successor_fixtures.hpp"
#include "tyr/formalism/planning/environment_actions.hpp"

#include <algorithm>
#include <array>
#include <concepts>
#include <filesystem>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <runir/kr/relational/syntax/repository.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/description_logic/semantics/denotation_repository.hpp>
#include <runir/kr/policy/semantics/execution_repository.hpp>
#include "runir/kr/policy/semantics/successor_expander_detail.hpp"
#include "runir/kr/policy/semantics/successor_expander_impl.hpp"
#include <runir/kr/policy/syntax/parser.hpp>
#include <runir/kr/policy/semantics/execution_data.hpp>
#include <runir/kr/policy/semantics/execution_storage.hpp>
#include <runir/kr/policy/syntax/formatter.hpp>
#include <runir/kr/policy/semantics/program_executor.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/policy/semantics/rule_evaluator_concepts.hpp>
#include <runir/kr/task_context.hpp>
#include <set>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <tyr/planning/successors/successor_generator.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>

namespace runir::tests
{

/// A planning state being built, read through its task's state repository.
template<tyr::TaskKind Kind>
using StateBuilder = urd::builder<tyr::planning::State<Kind>, tyr::planning::StateRepository<Kind>>;

/// A child's builder, where it holds one (a transient storage's states hold their planning state, activation and
/// registers built).
template<typename T, typename C, typename K>
auto& built_of(urd::basic_child<T, C, K>& child)
{ return urd::built(child); }

/// A program state's memory state (interned, as its activation holds it in either form).
template<typename S>
auto memory_state_of(const S& state)
{
    return urd::visit_view(state.module_state(), [](const auto& activation) { return urd::interned_view(activation.memory_state()); });
}

/// A stored program state's planning state, as built.
template<typename P>
auto& built_state(P& program_state)
{ return built_of(program_state.state); }

/// A stored program state's registers, as built (in its activation, as built).
template<typename P>
auto& built_registers(P& program_state)
{ return built_of(built_of(program_state.module_state).registers); }

inline auto create_register(kr::policy::Repository& repository, const std::string& name, ygg::uint_t identifier)
{
    auto data = urd::data<kr::indexicals::Register<kr::description_logic::ConceptTag>>(name, kr::description_logic::RegisterIdentifier<kr::description_logic::ConceptTag>(identifier));
    return repository.insert(data).first;
}

template<typename FeatureTag, kr::description_logic::ValueCategoryTag Category>
auto create_feature(kr::policy::Repository& repository, urd::index<kr::description_logic::Constructor<Category>> expression, const std::string& name)
{
    auto concrete_data = urd::data<kr::description_logic::adaptors::ConcreteFeature<FeatureTag>>();
    concrete_data.feature = expression;
    const auto concrete = repository.insert(concrete_data).first;
    auto feature_data = urd::data<kr::features::Feature<FeatureTag>>(concrete.index(), name);
    return repository.insert(feature_data).first;
}

inline auto create_concept_feature(kr::policy::Repository& repository, urd::index<kr::description_logic::Constructor<kr::description_logic::ConceptTag>> expression, const std::string& name)
{ return create_feature<kr::features::RelationTag>(repository, expression, name); }

template<tyr::TaskKind Kind>
auto create_task_context(const std::filesystem::path& domain, const std::filesystem::path& task_file)
{
    datasets::TaskSearchContextPtr<Kind> search_context;
    if constexpr (std::same_as<Kind, tyr::GroundTag>)
        search_context = make_ground_context(domain, task_file);
    else
        search_context = make_lifted_context(domain, task_file);
    return kr::TaskContext<Kind>::create(kr::DomainContext::create(search_context->task->domain()), search_context);
}

template<tyr::TaskKind Kind, kr::policy::RuleKind Tag>
void expect_unknown_action_rejected_during_preparation()
{
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/policy/choose";
    const auto task_context = create_task_context<Kind>(directory / "domain.pddl", directory / "task.pddl");
    auto& repository = *task_context->domain_context->policy_repository;
    const auto parsed = kr::policy::parse_module(R"(
(:module (:symbol actions) (:arguments) (:registers)
  (:entry source) (:memory source unreachable)
  (:features (:relation (:symbol Moves) (:expression (q_atomic_state "edge" (from to)))))
  (:rules))
)",
                                                      task_context->search_context->task->domain().domain(),
                                                      repository);
    // Programmatic rules can bypass the parser's schema lookup. Even an
    // unreachable rule must have its action resolved when preparing the program.
    auto action_data = urd::data<kr::policy::Rule<Tag>> {};
    action_data.source = create_memory_state(repository, "unreachable").index();
    action_data.target = parsed.entry_memory_state().index();
    action_data.action_name = "missing-action";
    if constexpr (std::same_as<Tag, kr::policy::ActionTag>)
        action_data.feature = parsed.relation_features()[0].index();
    const auto action_rule = repository.insert(action_data).first;
    auto variant_data = urd::data<kr::policy::RuleVariant>(std::string("missing-schema"), action_rule.index());
    const auto variant = repository.insert(variant_data).first;
    auto module_data = runir::tests::copy_fields(*parsed.context()[parsed.index()]);
    auto transition = urd::Store<urd::sequence<urd::index<kr::policy::RuleVariant>>, urd::flat> {};
    transition.push_back(variant.index());
    module_data.memory_transitions.push_back(std::move(transition));
    kr::policy::canonicalize(module_data);
    const auto module_ = repository.insert(module_data).first;
    const auto program = create_program(repository, module_, { module_ });
    const auto num_states = task_context->search_context->state_repository->template size<::tyr::planning::State<Kind>>();
    try
    {
        auto expander = kr::policy::SuccessorExpander<Kind>(task_context, program);
        FAIL() << "Preparing an unknown action schema must fail before state evaluation";
    }
    catch (const std::logic_error& error)
    {
        if constexpr (std::same_as<Tag, kr::policy::ActionTag>)
            EXPECT_EQ(std::string(error.what()), "Action rule: action schema does not exist in the domain.");
        else
            EXPECT_EQ(std::string(error.what()), "Do rule: action schema does not exist in the domain.");
    }
    EXPECT_EQ(task_context->search_context->state_repository->template size<::tyr::planning::State<Kind>>(), num_states);
}

}  // namespace runir::tests

#endif
