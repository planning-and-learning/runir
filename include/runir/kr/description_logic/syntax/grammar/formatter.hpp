// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_FORMATTER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_FORMATTER_HPP_

#include "runir/formatter.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/syntax/formatter.hpp"
#include "runir/kr/description_logic/syntax/grammar/declarations.hpp"

#include <fmt/format.h>
#include <urd/elements/view.hpp>

// A grammar's records (through grammar::Repository): format is defined in src/kr/description_logic/syntax/grammar/formatter.cpp,
// and explicitly instantiated there for each category. Its constructors are written by runir/kr/description_logic/syntax/formatter.hpp.

/// A non-terminal: its name.
template<runir::kr::description_logic::CategoryTag Category>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::grammar::NonTerminal<Category>, runir::kr::description_logic::grammar::Repository>> :
    runir::detail::without_format_spec
{
    fmt::format_context::iterator
    format(const urd::index_view<runir::kr::description_logic::grammar::NonTerminal<Category>, runir::kr::description_logic::grammar::Repository>& value,
           fmt::format_context& context) const;
};

/// A derivation rule: (lhs (alternative or alternative ...)), a constructor alternative without its parentheses.
template<runir::kr::description_logic::CategoryTag Category>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::grammar::DerivationRule<Category>, runir::kr::description_logic::grammar::Repository>> :
    runir::detail::without_format_spec
{
    fmt::format_context::iterator
    format(const urd::index_view<runir::kr::description_logic::grammar::DerivationRule<Category>, runir::kr::description_logic::grammar::Repository>& value,
           fmt::format_context& context) const;
};

/// A grammar: (, its derivation rules one per line indented by 4 (concept, then role), ), each line
/// ending in a newline.
template<>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::grammar::GrammarTag, runir::kr::description_logic::grammar::Repository>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::description_logic::grammar::GrammarTag, runir::kr::description_logic::grammar::Repository>& value,
                                         fmt::format_context& context) const;
};

#endif
