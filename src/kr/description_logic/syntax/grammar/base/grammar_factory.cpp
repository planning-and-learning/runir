// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/syntax/grammar/grammar_factory.hpp"

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/syntax/grammar/repository.hpp"
#include "runir/kr/description_logic/syntax/grammar/parser.hpp"
#include "runir/kr/propositional/declarations.hpp"

#include <fmt/ranges.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tyr/formalism/repository.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::description_logic::grammar
{
namespace
{

std::string_view boolean_keyword(bool value) { return value ? runir::kr::propositional::TrueTag::keyword : runir::kr::propositional::FalseTag::keyword; }

std::string quote(std::string_view value)
{
    auto result = std::string { "\"" };
    for (const auto ch : value)
    {
        if (ch == '"' || ch == '\\')
            result.push_back('\\');
        result.push_back(ch);
    }
    result.push_back('"');
    return result;
}

void add_rule(std::stringstream& out, const std::string& lhs, const std::string& rhs) { out << "    (" << lhs << " (" << rhs << "))\n"; }

std::string category_prefix(runir::kr::description_logic::ConceptTag) { return "c"; }

std::string category_prefix(runir::kr::description_logic::RoleTag) { return "r"; }


template<runir::kr::description_logic::CategoryTag Category>
std::string next_non_terminal(size_t& next_index)
{ return category_prefix(Category {}) + "_" + std::to_string(next_index++); }

void add_concept_intersection(std::stringstream& out, urd::Store<urd::sequence<std::string>>& heads, size_t& next_concept, const std::string& concept_)
{
    const auto head = next_non_terminal<runir::kr::description_logic::ConceptTag>(next_concept);
    heads.push_back(head);
    add_rule(out, head, std::string(runir::kr::description_logic::ConceptIntersectionSyntaxTag::keyword) + " " + concept_ + " " + concept_);
}

void add_concept_negation(std::stringstream& out, urd::Store<urd::sequence<std::string>>& heads, size_t& next_concept, const std::string& concept_)
{
    const auto head = next_non_terminal<runir::kr::description_logic::ConceptTag>(next_concept);
    heads.push_back(head);
    add_rule(out, head, std::string(runir::kr::description_logic::NegationTag::keyword) + " " + concept_);
}

void add_concept_existential_quantification(std::stringstream& out,
                                            urd::Store<urd::sequence<std::string>>& heads,
                                            size_t& next_concept,
                                            const std::string& role,
                                            const std::string& concept_)
{
    const auto head = next_non_terminal<runir::kr::description_logic::ConceptTag>(next_concept);
    heads.push_back(head);
    add_rule(out, head, std::string(runir::kr::description_logic::ExistentialQuantificationTag::keyword) + " " + role + " " + concept_);
}

void add_concept_value_restriction(std::stringstream& out,
                                   urd::Store<urd::sequence<std::string>>& heads,
                                   size_t& next_concept,
                                   const std::string& role,
                                   const std::string& concept_)
{
    const auto head = next_non_terminal<runir::kr::description_logic::ConceptTag>(next_concept);
    heads.push_back(head);
    add_rule(out, head, std::string(runir::kr::description_logic::ValueRestrictionTag::keyword) + " " + role + " " + concept_);
}

void add_concept_agreement(std::stringstream& out, urd::Store<urd::sequence<std::string>>& heads, size_t& next_concept, const std::string& role)
{
    const auto head = next_non_terminal<runir::kr::description_logic::ConceptTag>(next_concept);
    heads.push_back(head);
    add_rule(out, head, std::string(runir::kr::description_logic::AgreementTag::keyword) + " " + role + " " + role);
}

void add_concept_bot(std::stringstream& out, urd::Store<urd::sequence<std::string>>& heads, size_t& next_concept)
{
    const auto head = next_non_terminal<runir::kr::description_logic::ConceptTag>(next_concept);
    heads.push_back(head);
    add_rule(out, head, std::string(runir::kr::description_logic::BotTag::keyword));
}

void add_concept_top(std::stringstream& out, urd::Store<urd::sequence<std::string>>& heads, size_t& next_concept)
{
    const auto head = next_non_terminal<runir::kr::description_logic::ConceptTag>(next_concept);
    heads.push_back(head);
    add_rule(out, head, std::string(runir::kr::description_logic::TopTag::keyword));
}

void add_concept_nominal(std::stringstream& out, urd::Store<urd::sequence<std::string>>& heads, size_t& next_concept, std::string_view object_name)
{
    const auto head = next_non_terminal<runir::kr::description_logic::ConceptTag>(next_concept);
    heads.push_back(head);
    add_rule(out, head, std::string(runir::kr::description_logic::NominalTag::keyword) + " " + quote(object_name));
}

void add_role_transitive_closure(std::stringstream& out, urd::Store<urd::sequence<std::string>>& heads, size_t& next_role, const std::string& role_primitive)
{
    const auto head = next_non_terminal<runir::kr::description_logic::RoleTag>(next_role);
    heads.push_back(head);
    add_rule(out, head, std::string(runir::kr::description_logic::TransitiveClosureTag::keyword) + " " + role_primitive);
}

void add_role_inverse(std::stringstream& out, urd::Store<urd::sequence<std::string>>& heads, size_t& next_role, const std::string& role_primitive)
{
    const auto head = next_non_terminal<runir::kr::description_logic::RoleTag>(next_role);
    heads.push_back(head);
    add_rule(out, head, std::string(runir::kr::description_logic::InverseTag::keyword) + " " + role_primitive);
}

template<runir::kr::description_logic::CategoryTag Category>
void add_atomic_state(std::stringstream& out,
                      urd::Store<urd::sequence<std::string>>& heads,
                      size_t& next_index,
                      std::string_view keyword,
                      std::string_view predicate_name)
{
    const auto head = next_non_terminal<Category>(next_index);
    heads.push_back(head);
    add_rule(out, head, std::string(keyword) + " " + quote(predicate_name));
}

template<runir::kr::description_logic::CategoryTag Category>
void add_atomic_goal(std::stringstream& out,
                     urd::Store<urd::sequence<std::string>>& heads,
                     size_t& next_index,
                     std::string_view keyword,
                     std::string_view predicate_name)
{
    for (const auto polarity : { true, false })
    {
        const auto head = next_non_terminal<Category>(next_index);
        heads.push_back(head);
        add_rule(out, head, std::string(keyword) + " " + quote(predicate_name) + " " + std::string(boolean_keyword(polarity)));
    }
}

template<tyr::formalism::FactKind FactKind>
void add_predicate_primitives(tyr::formalism::DomainView domain,
                              std::stringstream& out,
                              urd::Store<urd::sequence<std::string>>& concept_heads,
                              urd::Store<urd::sequence<std::string>>& role_heads,
                              size_t& next_concept,
                              size_t& next_role)
{
    for (const auto predicate : domain.template predicates<FactKind>())
    {
        // ponytail: nullary predicates are propositional atoms, not DL; grammars generate them again once they range over
        // features (step 6).
        if (predicate.arity() == 1)
        {
            add_atomic_state<runir::kr::description_logic::ConceptTag>(out,
                                                        concept_heads,
                                                        next_concept,
                                                        runir::kr::description_logic::ConceptAtomicStateSyntaxTag::keyword,
                                                        predicate.name());
            add_atomic_goal<runir::kr::description_logic::ConceptTag>(out, concept_heads, next_concept, runir::kr::description_logic::ConceptAtomicGoalSyntaxTag::keyword, predicate.name());
        }
        else if (predicate.arity() == 2)
        {
            add_atomic_state<runir::kr::description_logic::RoleTag>(out, role_heads, next_role, runir::kr::description_logic::RoleAtomicStateSyntaxTag::keyword, predicate.name());
            add_atomic_goal<runir::kr::description_logic::RoleTag>(out, role_heads, next_role, runir::kr::description_logic::RoleAtomicGoalSyntaxTag::keyword, predicate.name());
        }
    }
}

template<runir::kr::description_logic::CategoryTag Category>
void add_category_rules(std::stringstream& rule_out,
                        const std::string& start,
                        const std::string& category_symbol,
                        const std::string& primitive,
                        urd::Store<urd::sequence<std::string>>& heads,
                        urd::Store<urd::sequence<std::string>>& primitive_heads)
{
    if (!primitive_heads.empty())
    {
        if (primitive.empty())
        {
            heads.insert(heads.end(), primitive_heads.begin(), primitive_heads.end());
        }
        else
        {
            heads.push_back(primitive);
            add_rule(rule_out, primitive, fmt::format("{}", fmt::join(primitive_heads, " or ")));
        }
    }

    // A category without constructors has no rules.
    if (heads.empty())
        return;
    add_rule(rule_out, start, category_symbol);
    add_rule(rule_out, category_symbol, fmt::format("{}", fmt::join(heads, " or ")));
}

}  // namespace

GrammarView GrammarFactory::create(GrammarSpecification specification, tyr::formalism::DomainView domain, Repository& repository)
{ return runir::kr::description_logic::grammar::parse_grammar(create_description(specification, domain), domain, repository); }

std::string GrammarFactory::create_description(GrammarSpecification specification, tyr::formalism::DomainView domain)
{
    switch (specification)
    {
        case GrammarSpecification::FRANCE_ET_AL_AAAI2021:
            return create_france_et_al_aaai2021_description(domain);
    }

    throw std::runtime_error(fmt::format("Unknown grammar specification: {}.", static_cast<int>(specification)));
}

GrammarView GrammarFactory::create_france_et_al_aaai2021(tyr::formalism::DomainView domain, Repository& repository)
{ return runir::kr::description_logic::grammar::parse_grammar(create_france_et_al_aaai2021_description(domain), domain, repository); }

std::string GrammarFactory::create_france_et_al_aaai2021_description(tyr::formalism::DomainView domain)
{
    auto next_concept = size_t { 0 };
    auto next_role = size_t { 0 };

    const auto concept_start = next_non_terminal<runir::kr::description_logic::ConceptTag>(next_concept);
    const auto concept_ = next_non_terminal<runir::kr::description_logic::ConceptTag>(next_concept);
    const auto concept_primitive = next_non_terminal<runir::kr::description_logic::ConceptTag>(next_concept);
    const auto role_start = next_non_terminal<runir::kr::description_logic::RoleTag>(next_role);
    const auto role = next_non_terminal<runir::kr::description_logic::RoleTag>(next_role);
    const auto role_primitive = next_non_terminal<runir::kr::description_logic::RoleTag>(next_role);

    auto primitive_concept_heads = urd::Store<urd::sequence<std::string>> {};
    auto primitive_role_heads = urd::Store<urd::sequence<std::string>> {};

    auto concept_heads = urd::Store<urd::sequence<std::string>> {};
    auto role_heads = urd::Store<urd::sequence<std::string>> {};

    auto rule_out = std::stringstream {};
    rule_out << "(\n";

    add_concept_bot(rule_out, primitive_concept_heads, next_concept);
    add_concept_top(rule_out, primitive_concept_heads, next_concept);

    for (const auto object : domain.constants())
        add_concept_nominal(rule_out, primitive_concept_heads, next_concept, object.name());

    add_predicate_primitives<tyr::formalism::StaticTag>(domain,
                                                        rule_out,
                                                        primitive_concept_heads,
                                                        primitive_role_heads,
                                                        next_concept,
                                                        next_role);
    add_predicate_primitives<tyr::formalism::FluentTag>(domain,
                                                        rule_out,
                                                        primitive_concept_heads,
                                                        primitive_role_heads,
                                                        next_concept,
                                                        next_role);
    add_predicate_primitives<tyr::formalism::DerivedTag>(domain,
                                                         rule_out,
                                                         primitive_concept_heads,
                                                         primitive_role_heads,
                                                         next_concept,
                                                         next_role);

    add_concept_intersection(rule_out, concept_heads, next_concept, concept_);
    add_concept_negation(rule_out, concept_heads, next_concept, concept_);
    add_concept_existential_quantification(rule_out, concept_heads, next_concept, role, concept_);
    add_concept_value_restriction(rule_out, concept_heads, next_concept, role, concept_);
    add_concept_agreement(rule_out, concept_heads, next_concept, role);

    add_role_transitive_closure(rule_out, role_heads, next_role, role_primitive);
    add_role_inverse(rule_out, role_heads, next_role, role_primitive);

    add_category_rules<runir::kr::description_logic::ConceptTag>(rule_out, concept_start, concept_, concept_primitive, concept_heads, primitive_concept_heads);
    add_category_rules<runir::kr::description_logic::RoleTag>(rule_out, role_start, role, role_primitive, role_heads, primitive_role_heads);

    auto out = std::stringstream {};
    out << rule_out.str();
    out << ")\n";
    return out.str();
}

}  // namespace runir::kr::description_logic::grammar
