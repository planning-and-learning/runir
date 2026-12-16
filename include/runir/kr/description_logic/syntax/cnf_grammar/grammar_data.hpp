// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_GRAMMAR_DATA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_GRAMMAR_DATA_HPP_

#include "runir/kr/description_logic/syntax/cnf_grammar/declarations.hpp"

#include <cista/containers/optional.h>
#include <optional>
#include <tuple>
#include <tyr/formalism/declarations.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>

namespace urd
{

template<>
struct data<runir::kr::description_logic::cnf_grammar::Grammar>
{
    urd::key<runir::kr::description_logic::cnf_grammar::Grammar> index;
    urd::flat_optional<urd::index<runir::kr::description_logic::cnf_grammar::NonTerminal<runir::kr::description_logic::ConceptTag>>> concept_start;
    urd::flat_optional<urd::index<runir::kr::description_logic::cnf_grammar::NonTerminal<runir::kr::description_logic::RoleTag>>> role_start;
    urd::Store<urd::sequence<urd::index<runir::kr::description_logic::cnf_grammar::DerivationRule<runir::kr::description_logic::ConceptTag>>>, urd::flat> concept_derivation_rules;
    urd::Store<urd::sequence<urd::index<runir::kr::description_logic::cnf_grammar::DerivationRule<runir::kr::description_logic::RoleTag>>>, urd::flat> role_derivation_rules;
    urd::Store<urd::sequence<urd::index<runir::kr::description_logic::cnf_grammar::SubstitutionRule<runir::kr::description_logic::ConceptTag>>>, urd::flat> concept_substitution_rules;
    urd::Store<urd::sequence<urd::index<runir::kr::description_logic::cnf_grammar::SubstitutionRule<runir::kr::description_logic::RoleTag>>>, urd::flat> role_substitution_rules;
    urd::index<::tyr::formalism::Domain> domain;

    data() = default;

    data(urd::flat_optional<urd::index<runir::kr::description_logic::cnf_grammar::NonTerminal<runir::kr::description_logic::ConceptTag>>> concept_start_,
         urd::flat_optional<urd::index<runir::kr::description_logic::cnf_grammar::NonTerminal<runir::kr::description_logic::RoleTag>>> role_start_,
         urd::Store<urd::sequence<urd::index<runir::kr::description_logic::cnf_grammar::DerivationRule<runir::kr::description_logic::ConceptTag>>>, urd::flat> concept_derivation_rules_,
         urd::Store<urd::sequence<urd::index<runir::kr::description_logic::cnf_grammar::DerivationRule<runir::kr::description_logic::RoleTag>>>, urd::flat> role_derivation_rules_,
         urd::Store<urd::sequence<urd::index<runir::kr::description_logic::cnf_grammar::SubstitutionRule<runir::kr::description_logic::ConceptTag>>>, urd::flat> concept_substitution_rules_,
         urd::Store<urd::sequence<urd::index<runir::kr::description_logic::cnf_grammar::SubstitutionRule<runir::kr::description_logic::RoleTag>>>, urd::flat> role_substitution_rules_,
         urd::index<::tyr::formalism::Domain> domain_) :
        index(),
        concept_start(std::move(concept_start_)),
        role_start(std::move(role_start_)),
        concept_derivation_rules(std::move(concept_derivation_rules_)),
        role_derivation_rules(std::move(role_derivation_rules_)),
        concept_substitution_rules(std::move(concept_substitution_rules_)),
        role_substitution_rules(std::move(role_substitution_rules_)),
        domain(domain_)
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"concept_start", &data::concept_start>,
                           urd::field<"role_start", &data::role_start>,
                           urd::field<"concept_derivation_rules", &data::concept_derivation_rules>,
                           urd::field<"role_derivation_rules", &data::role_derivation_rules>,
                           urd::field<"concept_substitution_rules", &data::concept_substitution_rules>,
                           urd::field<"role_substitution_rules", &data::role_substitution_rules>,
                           urd::field<"domain", &data::domain>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::cnf_grammar::Grammar> key() const noexcept { return urd::key<runir::kr::description_logic::cnf_grammar::Grammar>(index); }
};

}  // namespace urd

namespace runir::kr::description_logic::cnf_grammar
{
/// The member of a grammar record (or of its builder, Data) holding the start non-terminal of a category.
template<CategoryTag Category, typename Data = urd::data<Grammar>>
consteval auto start_member() noexcept
{
    if constexpr (std::same_as<Category, ConceptTag>)
        return &Data::concept_start;
    else
    {
        static_assert(std::same_as<Category, RoleTag>);
        return &Data::role_start;
    }
}

/// The member of a grammar record (or of its builder, Data) holding the derivation rules of a category.
template<CategoryTag Category, typename Data = urd::data<Grammar>>
consteval auto derivation_rules_member() noexcept
{
    if constexpr (std::same_as<Category, ConceptTag>)
        return &Data::concept_derivation_rules;
    else
    {
        static_assert(std::same_as<Category, RoleTag>);
        return &Data::role_derivation_rules;
    }
}

/// The member of a grammar record (or of its builder, Data) holding the substitution rules of a category.
template<CategoryTag Category, typename Data = urd::data<Grammar>>
consteval auto substitution_rules_member() noexcept
{
    if constexpr (std::same_as<Category, ConceptTag>)
        return &Data::concept_substitution_rules;
    else
    {
        static_assert(std::same_as<Category, RoleTag>);
        return &Data::role_substitution_rules;
    }
}
}  // namespace runir::kr::description_logic::cnf_grammar

#endif
