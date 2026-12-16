// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include <concepts>
#include <runir/kr/description_logic/syntax/cnf_grammar/repository.hpp>
#include <runir/kr/description_logic/syntax/cnf_grammar/generate.hpp>
#include <runir/kr/description_logic/syntax/grammar/repository.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/policy/semantics/execution_repository.hpp>
#include <runir/kr/policy/semantics/execution_data.hpp>
#include <runir/kr/policy/semantics/execution_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::tests::description_logic_family_traits
{
namespace
{

consteval bool distinct_repository_contexts()
{
    return !std::same_as<kr::description_logic::Repository, kr::description_logic::grammar::Repository>
           && !std::same_as<kr::description_logic::Repository, kr::description_logic::cnf_grammar::Repository>
           && !std::same_as<kr::description_logic::grammar::Repository, kr::description_logic::cnf_grammar::Repository>;
}

static_assert(distinct_repository_contexts());

template<typename Category>
concept InputCategory = requires {
    typename kr::description_logic::Input<Category>;
    typename kr::description_logic::InputIdentifier<Category>;
    typename kr::description_logic::InputView<Category>;
};

static_assert(InputCategory<kr::description_logic::ConceptTag> && InputCategory<kr::description_logic::RoleTag>);

template<typename Kind>
concept GeneratesConstructors =
    requires(kr::description_logic::cnf_grammar::GrammarView grammar,
             const urd::Store<urd::sequence<tyr::planning::StateView<Kind>>>& states,
             kr::description_logic::Repository& constructors,
             kr::description_logic::semantics::DenotationRepository& denotations,
             const kr::description_logic::cnf_grammar::GenerateOptions& options) { kr::description_logic::cnf_grammar::generate<Kind>(grammar, states, constructors, denotations, options); };

static_assert(GeneratesConstructors<tyr::GroundTag>);
static_assert(GeneratesConstructors<tyr::LiftedTag>);

static_assert(kr::description_logic::ConceptConstructorTag<kr::description_logic::InputTag>);

consteval bool can_checkout_constructors()
{
    return requires(kr::description_logic::Builder& builder, kr::description_logic::grammar::Builder& grammar_builder, kr::description_logic::cnf_grammar::Builder& cnf_builder) {
        kr::description_logic::checkout<kr::description_logic::Concept<kr::description_logic::SemanticFamily, kr::description_logic::TopTag>>(builder);
        kr::description_logic::grammar::checkout<kr::description_logic::Concept<kr::description_logic::grammar::GrammarFamily, kr::description_logic::TopTag>>(grammar_builder);
        kr::description_logic::cnf_grammar::checkout<kr::description_logic::Concept<kr::description_logic::cnf_grammar::CnfGrammarFamily, kr::description_logic::TopTag>>(cnf_builder);
    };
}

static_assert(can_checkout_constructors());

template<typename B>
concept SemanticCheckout = requires(B& builder) { kr::description_logic::checkout<kr::description_logic::Concept<kr::description_logic::SemanticFamily, kr::description_logic::TopTag>>(builder); };

static_assert(!SemanticCheckout<kr::description_logic::grammar::Builder>);
static_assert(!SemanticCheckout<kr::description_logic::cnf_grammar::Builder>);

}  // namespace
}  // namespace runir::tests::description_logic_family_traits
