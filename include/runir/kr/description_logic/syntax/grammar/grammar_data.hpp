// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_GRAMMAR_DATA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_GRAMMAR_DATA_HPP_

#include "runir/kr/description_logic/syntax/grammar/declarations.hpp"
#include "runir/kr/description_logic/syntax/grammar/derivation_rule_data.hpp"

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
struct data<runir::kr::description_logic::grammar::GrammarTag>
{
    urd::key<runir::kr::description_logic::grammar::GrammarTag> index;
    urd::flat_optional<urd::index<runir::kr::description_logic::grammar::NonTerminal<runir::kr::description_logic::ConceptTag>>> concept_start;
    urd::flat_optional<urd::index<runir::kr::description_logic::grammar::NonTerminal<runir::kr::description_logic::RoleTag>>> role_start;
    urd::Store<urd::sequence<urd::index<runir::kr::description_logic::grammar::DerivationRule<runir::kr::description_logic::ConceptTag>>>, urd::flat> concept_derivation_rules;
    urd::Store<urd::sequence<urd::index<runir::kr::description_logic::grammar::DerivationRule<runir::kr::description_logic::RoleTag>>>, urd::flat> role_derivation_rules;
    urd::index<::tyr::formalism::Domain> domain;

    data() = default;

    data(urd::flat_optional<urd::index<runir::kr::description_logic::grammar::NonTerminal<runir::kr::description_logic::ConceptTag>>> concept_start_,
         urd::flat_optional<urd::index<runir::kr::description_logic::grammar::NonTerminal<runir::kr::description_logic::RoleTag>>> role_start_,
         urd::Store<urd::sequence<urd::index<runir::kr::description_logic::grammar::DerivationRule<runir::kr::description_logic::ConceptTag>>>, urd::flat> concept_derivation_rules_,
         urd::Store<urd::sequence<urd::index<runir::kr::description_logic::grammar::DerivationRule<runir::kr::description_logic::RoleTag>>>, urd::flat> role_derivation_rules_,
         urd::index<::tyr::formalism::Domain> domain_) :
        index(),
        concept_start(std::move(concept_start_)),
        role_start(std::move(role_start_)),
        concept_derivation_rules(std::move(concept_derivation_rules_)),
        role_derivation_rules(std::move(role_derivation_rules_)),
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
                           urd::field<"domain", &data::domain>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::grammar::GrammarTag> key() const noexcept { return urd::key<runir::kr::description_logic::grammar::GrammarTag>(index); }
};

}  // namespace urd

#endif
