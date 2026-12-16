// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_GRAMMAR_BUILDER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_GRAMMAR_BUILDER_HPP_

#include "runir/kr/description_logic/syntax/cnf_grammar/grammar_data.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/grammar_view.hpp"

#include <optional>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/planning/domain_builder.hpp>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace urd
{

/// The builder of Grammar: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::description_logic::cnf_grammar::Grammar, C>
{
    urd::key<runir::kr::description_logic::cnf_grammar::Grammar> index;
    std::optional<urd::child<runir::kr::description_logic::cnf_grammar::NonTerminal<runir::kr::description_logic::ConceptTag>, C>> concept_start;
    std::optional<urd::child<runir::kr::description_logic::cnf_grammar::NonTerminal<runir::kr::description_logic::RoleTag>, C>> role_start;
    urd::Store<urd::sequence<urd::child<runir::kr::description_logic::cnf_grammar::DerivationRule<runir::kr::description_logic::ConceptTag>, C>>> concept_derivation_rules;
    urd::Store<urd::sequence<urd::child<runir::kr::description_logic::cnf_grammar::DerivationRule<runir::kr::description_logic::RoleTag>, C>>> role_derivation_rules;
    urd::Store<urd::sequence<urd::child<runir::kr::description_logic::cnf_grammar::SubstitutionRule<runir::kr::description_logic::ConceptTag>, C>>> concept_substitution_rules;
    urd::Store<urd::sequence<urd::child<runir::kr::description_logic::cnf_grammar::SubstitutionRule<runir::kr::description_logic::RoleTag>, C>>> role_substitution_rules;
    urd::child<::tyr::formalism::Domain, ::tyr::formalism::Repository> domain;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"concept_start", &builder::concept_start>,
                           urd::field<"role_start", &builder::role_start>,
                           urd::field<"concept_derivation_rules", &builder::concept_derivation_rules>,
                           urd::field<"role_derivation_rules", &builder::role_derivation_rules>,
                           urd::field<"concept_substitution_rules", &builder::concept_substitution_rules>,
                           urd::field<"role_substitution_rules", &builder::role_substitution_rules>,
                           urd::field<"domain", &builder::domain>> {};
    }
};

}  // namespace urd

#endif
