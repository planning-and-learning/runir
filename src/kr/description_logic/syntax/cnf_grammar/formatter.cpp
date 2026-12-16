// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/syntax/cnf_grammar/formatter.hpp"

#include "runir/kr/description_logic/syntax/cnf_grammar/repository.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/declarations_instantiations.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/derivation_rule_view.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/grammar_view.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/non_terminal_view.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/substitution_rule_view.hpp"

#include <fmt/format.h>
#include <string_view>
#include <tyr/formalism/declarations_instantiations.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <utility>
#include <variant>
#include <yggdrasil/formatting/cista_formatters.hpp>

namespace description_logic = runir::kr::description_logic;

template<description_logic::CategoryTag Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<description_logic::cnf_grammar::NonTerminal<Category>, description_logic::cnf_grammar::Repository>>::format(
    const urd::index_view<description_logic::cnf_grammar::NonTerminal<Category>, description_logic::cnf_grammar::Repository>& value,
    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", value.name().str()); }

template<description_logic::CategoryTag Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<description_logic::cnf_grammar::DerivationRule<Category>, description_logic::cnf_grammar::Repository>>::format(
    const urd::index_view<description_logic::cnf_grammar::DerivationRule<Category>, description_logic::cnf_grammar::Repository>& value,
    fmt::format_context& context) const
{
    auto out = fmt::format_to(context.out(), "({} (", value.lhs());
    std::visit([&out](auto constructor) { out = fmt::format_to(out, "{}", std::pair { constructor, description_logic::Unparenthesized {} }); }, value.rhs());
    return fmt::format_to(out, "))");
}

template<description_logic::CategoryTag Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<description_logic::cnf_grammar::SubstitutionRule<Category>, description_logic::cnf_grammar::Repository>>::format(
    const urd::index_view<description_logic::cnf_grammar::SubstitutionRule<Category>, description_logic::cnf_grammar::Repository>& value,
    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "({} ({}))", value.lhs(), value.rhs()); }

fmt::format_context::iterator
fmt::formatter<urd::index_view<description_logic::cnf_grammar::Grammar, description_logic::cnf_grammar::Repository>>::format(const urd::index_view<description_logic::cnf_grammar::Grammar, description_logic::cnf_grammar::Repository>& value,
                                                                                fmt::format_context& context) const
{
    auto out = fmt::format_to(context.out(), "(\n");
    const auto write = [&out](auto rules)
    {
        for (auto rule : rules)
            out = fmt::format_to(out, "    {}\n", rule);
    };
    write(value.derivation_rules<description_logic::ConceptTag>());
    write(value.derivation_rules<description_logic::RoleTag>());
    write(value.substitution_rules<description_logic::ConceptTag>());
    write(value.substitution_rules<description_logic::RoleTag>());
    return fmt::format_to(out, ")\n");
}

// Each category (description_logic::GrammarCategoryTags).
template struct fmt::formatter<urd::index_view<description_logic::cnf_grammar::NonTerminal<description_logic::ConceptTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::cnf_grammar::NonTerminal<description_logic::RoleTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::cnf_grammar::DerivationRule<description_logic::ConceptTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::cnf_grammar::DerivationRule<description_logic::RoleTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::cnf_grammar::SubstitutionRule<description_logic::ConceptTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::cnf_grammar::SubstitutionRule<description_logic::RoleTag>, description_logic::cnf_grammar::Repository>>;

// The writers of runir::kr::description_logic::cnf_grammar::Repository's builders and their views, and the comparisons and hashes of the builders
// (urd::out_of_line: runir/kr/description_logic/syntax/cnf_grammar/declarations.hpp).
URD_OUT_OF_LINE(runir::kr::description_logic::cnf_grammar::Repository, 47)
