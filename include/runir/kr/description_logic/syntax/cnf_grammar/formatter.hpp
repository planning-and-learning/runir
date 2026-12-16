// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_FORMATTER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_FORMATTER_HPP_

#include "runir/formatter.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/declarations.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/syntax/formatter.hpp"

#include <fmt/format.h>
#include <urd/elements/view.hpp>

// A CNF grammar's records (through cnf_grammar::Repository): format is defined in
// src/kr/description_logic/syntax/cnf_grammar/formatter.cpp, and explicitly instantiated there for each category. Its constructors are
// written by runir/kr/description_logic/syntax/formatter.hpp.

/// A non-terminal: its name.
template<runir::kr::description_logic::CategoryTag Category>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::cnf_grammar::NonTerminal<Category>, runir::kr::description_logic::cnf_grammar::Repository>> :
    runir::detail::without_format_spec
{
    fmt::format_context::iterator
    format(const urd::index_view<runir::kr::description_logic::cnf_grammar::NonTerminal<Category>, runir::kr::description_logic::cnf_grammar::Repository>& value,
           fmt::format_context& context) const;
};

/// A derivation rule: (lhs (constructor)), the constructor without its parentheses.
template<runir::kr::description_logic::CategoryTag Category>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::cnf_grammar::DerivationRule<Category>, runir::kr::description_logic::cnf_grammar::Repository>> :
    runir::detail::without_format_spec
{
    fmt::format_context::iterator
    format(const urd::index_view<runir::kr::description_logic::cnf_grammar::DerivationRule<Category>, runir::kr::description_logic::cnf_grammar::Repository>& value,
           fmt::format_context& context) const;
};

/// A substitution rule: (lhs (rhs)), both non-terminals.
template<runir::kr::description_logic::CategoryTag Category>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::cnf_grammar::SubstitutionRule<Category>, runir::kr::description_logic::cnf_grammar::Repository>> :
    runir::detail::without_format_spec
{
    fmt::format_context::iterator
    format(const urd::index_view<runir::kr::description_logic::cnf_grammar::SubstitutionRule<Category>, runir::kr::description_logic::cnf_grammar::Repository>& value,
           fmt::format_context& context) const;
};

/// A CNF grammar: (, its derivation rules then its substitution rules one per line indented by 4 (each by concept,
/// then role), ), each line ending in a newline.
template<>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::cnf_grammar::Grammar, runir::kr::description_logic::cnf_grammar::Repository>> :
    runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::description_logic::cnf_grammar::Grammar, runir::kr::description_logic::cnf_grammar::Repository>& value,
                                         fmt::format_context& context) const;
};

#endif
