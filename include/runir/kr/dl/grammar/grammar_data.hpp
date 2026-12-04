// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_GRAMMAR_GRAMMAR_DATA_HPP_
#define RUNIR_GRAMMAR_GRAMMAR_DATA_HPP_

#include "runir/kr/dl/grammar/declarations.hpp"
#include "runir/kr/dl/grammar/derivation_rule_data.hpp"

#include <cista/containers/optional.h>
#include <optional>
#include <tuple>
#include <tyr/formalism/declarations.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>

namespace urd
{

template<>
struct data<runir::kr::dl::grammar::GrammarTag>
{
    urd::key<runir::kr::dl::grammar::GrammarTag> index;
    urd::flat_optional<urd::index<runir::kr::dl::grammar::NonTerminal<runir::kr::dl::ConceptTag>>> concept_start;
    urd::flat_optional<urd::index<runir::kr::dl::grammar::NonTerminal<runir::kr::dl::RoleTag>>> role_start;
    urd::flat_optional<urd::index<runir::kr::dl::grammar::NonTerminal<runir::kr::dl::BooleanTag>>> boolean_start;
    urd::flat_optional<urd::index<runir::kr::dl::grammar::NonTerminal<runir::kr::dl::NumericalTag>>> numerical_start;
    urd::flat_vector<urd::index<runir::kr::dl::grammar::DerivationRule<runir::kr::dl::ConceptTag>>> concept_derivation_rules;
    urd::flat_vector<urd::index<runir::kr::dl::grammar::DerivationRule<runir::kr::dl::RoleTag>>> role_derivation_rules;
    urd::flat_vector<urd::index<runir::kr::dl::grammar::DerivationRule<runir::kr::dl::BooleanTag>>> boolean_derivation_rules;
    urd::flat_vector<urd::index<runir::kr::dl::grammar::DerivationRule<runir::kr::dl::NumericalTag>>> numerical_derivation_rules;
    urd::index<::tyr::formalism::Domain> domain;

    data() = default;

    data(urd::flat_optional<urd::index<runir::kr::dl::grammar::NonTerminal<runir::kr::dl::ConceptTag>>> concept_start_,
         urd::flat_optional<urd::index<runir::kr::dl::grammar::NonTerminal<runir::kr::dl::RoleTag>>> role_start_,
         urd::flat_optional<urd::index<runir::kr::dl::grammar::NonTerminal<runir::kr::dl::BooleanTag>>> boolean_start_,
         urd::flat_optional<urd::index<runir::kr::dl::grammar::NonTerminal<runir::kr::dl::NumericalTag>>> numerical_start_,
         urd::flat_vector<urd::index<runir::kr::dl::grammar::DerivationRule<runir::kr::dl::ConceptTag>>> concept_derivation_rules_,
         urd::flat_vector<urd::index<runir::kr::dl::grammar::DerivationRule<runir::kr::dl::RoleTag>>> role_derivation_rules_,
         urd::flat_vector<urd::index<runir::kr::dl::grammar::DerivationRule<runir::kr::dl::BooleanTag>>> boolean_derivation_rules_,
         urd::flat_vector<urd::index<runir::kr::dl::grammar::DerivationRule<runir::kr::dl::NumericalTag>>> numerical_derivation_rules_,
         urd::index<::tyr::formalism::Domain> domain_) :
        index(),
        concept_start(std::move(concept_start_)),
        role_start(std::move(role_start_)),
        boolean_start(std::move(boolean_start_)),
        numerical_start(std::move(numerical_start_)),
        concept_derivation_rules(std::move(concept_derivation_rules_)),
        role_derivation_rules(std::move(role_derivation_rules_)),
        boolean_derivation_rules(std::move(boolean_derivation_rules_)),
        numerical_derivation_rules(std::move(numerical_derivation_rules_)),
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
                           urd::field<"boolean_start", &data::boolean_start>,
                           urd::field<"numerical_start", &data::numerical_start>,
                           urd::field<"concept_derivation_rules", &data::concept_derivation_rules>,
                           urd::field<"role_derivation_rules", &data::role_derivation_rules>,
                           urd::field<"boolean_derivation_rules", &data::boolean_derivation_rules>,
                           urd::field<"numerical_derivation_rules", &data::numerical_derivation_rules>,
                           urd::field<"domain", &data::domain>> {};
    }

    static constexpr auto identifying_members() noexcept
    {
        return urd::Members<&data::concept_start,
                            &data::role_start,
                            &data::boolean_start,
                            &data::numerical_start,
                            &data::concept_derivation_rules,
                            &data::role_derivation_rules,
                            &data::boolean_derivation_rules,
                            &data::numerical_derivation_rules,
                            &data::domain> {};
    }

    static constexpr auto cista_members() noexcept
    {
        return urd::Members<&data::index,
                            &data::concept_start,
                            &data::role_start,
                            &data::boolean_start,
                            &data::numerical_start,
                            &data::concept_derivation_rules,
                            &data::role_derivation_rules,
                            &data::boolean_derivation_rules,
                            &data::numerical_derivation_rules,
                            &data::domain> {};
    }

    [[nodiscard]] urd::key<runir::kr::dl::grammar::GrammarTag> key() const noexcept { return urd::key<runir::kr::dl::grammar::GrammarTag>(index); }
};

}  // namespace urd

#endif
