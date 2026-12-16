// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/syntax/grammar/formatter.hpp"

#include "runir/kr/description_logic/syntax/grammar/repository.hpp"
#include "runir/kr/description_logic/syntax/grammar/declarations_instantiations.hpp"
#include "runir/kr/description_logic/syntax/grammar/derivation_rule_view.hpp"
#include "runir/kr/description_logic/syntax/grammar/grammar_view.hpp"
#include "runir/kr/description_logic/syntax/grammar/non_terminal_view.hpp"

#include <concepts>
#include <fmt/format.h>
#include <string_view>
#include <tyr/formalism/declarations_instantiations.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <utility>
#include <variant>
#include <yggdrasil/formatting/cista_formatters.hpp>

namespace description_logic = runir::kr::description_logic;

template<description_logic::CategoryTag Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<description_logic::grammar::NonTerminal<Category>, description_logic::grammar::Repository>>::format(
    const urd::index_view<description_logic::grammar::NonTerminal<Category>, description_logic::grammar::Repository>& value,
    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", value.name().str()); }

template<description_logic::CategoryTag Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<description_logic::grammar::DerivationRule<Category>, description_logic::grammar::Repository>>::format(
    const urd::index_view<description_logic::grammar::DerivationRule<Category>, description_logic::grammar::Repository>& value,
    fmt::format_context& context) const
{
    auto out = fmt::format_to(context.out(), "({} (", value.lhs());
    auto separator = std::string_view {};
    for (auto symbol : value.rhs())
    {
        out = fmt::format_to(out, "{}", separator);
        separator = " or ";
        std::visit(
            [&out]<typename Arg>(Arg arg)
            {
                if constexpr (std::same_as<Arg, urd::index_view<description_logic::grammar::NonTerminal<Category>, description_logic::grammar::Repository>>)
                    out = fmt::format_to(out, "{}", arg);
                else
                    std::visit([&out](auto constructor) { out = fmt::format_to(out, "{}", std::pair { constructor, description_logic::Unparenthesized {} }); }, arg);
            },
            symbol);
    }
    return fmt::format_to(out, "))");
}

fmt::format_context::iterator
fmt::formatter<urd::index_view<description_logic::grammar::GrammarTag, description_logic::grammar::Repository>>::format(const urd::index_view<description_logic::grammar::GrammarTag, description_logic::grammar::Repository>& value,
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
    return fmt::format_to(out, ")\n");
}

// Each category (description_logic::GrammarCategoryTags).
template struct fmt::formatter<urd::index_view<description_logic::grammar::NonTerminal<description_logic::ConceptTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::grammar::NonTerminal<description_logic::RoleTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::grammar::DerivationRule<description_logic::ConceptTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::grammar::DerivationRule<description_logic::RoleTag>, description_logic::grammar::Repository>>;

// The writers of runir::kr::description_logic::grammar::Repository's builders and their views, and the comparisons and hashes of the builders (urd::out_of_line:
// runir/kr/description_logic/syntax/grammar/declarations.hpp).
URD_OUT_OF_LINE(runir::kr::description_logic::grammar::Repository, 45)
