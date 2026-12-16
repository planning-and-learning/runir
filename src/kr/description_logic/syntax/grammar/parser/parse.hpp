// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_SRC_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_PARSER_PARSE_HPP_
#define RUNIR_KR_SRC_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_PARSER_PARSE_HPP_

#include <yggdrasil/diagnostics/x3.hpp>

#include <boost/spirit/home/x3/support/traits/is_parser.hpp>
#include <concepts>
#include <sstream>
#include <string>

namespace runir::kr::description_logic::grammar::parser
{

template<std::default_initializable Ast, typename Parser>
    requires boost::spirit::x3::traits::is_parser<Parser>::value
void parse_ast(const std::string& description,
               const Parser& parser,
               Ast& result,
               ygg::diagnostics::StringErrorHandler& error_handler,
               const char* fallback_message)
{
    auto first = description.cbegin();
    if (!ygg::diagnostics::parse_full(first, description.cend(), parser, result, error_handler))
        throw ygg::diagnostics::DiagnosticContext::parse_error(error_handler, fallback_message, first);
}

template<std::default_initializable Ast, typename Parser>
    requires boost::spirit::x3::traits::is_parser<Parser>::value
Ast parse_ast(const std::string& description, const Parser& parser, const char* fallback_message)
{
    auto errors = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(description.cbegin(), description.cend(), errors);
    auto result = Ast {};
    parse_ast(description, parser, result, error_handler, fallback_message);
    return result;
}

}  // namespace runir::kr::description_logic::grammar::parser

#endif
