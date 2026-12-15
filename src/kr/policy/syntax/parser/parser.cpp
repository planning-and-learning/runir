// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/syntax/parser.hpp"

#include <yggdrasil/diagnostics/x3.hpp>
#include "kr/policy/syntax/parser/parsers.hpp"

#include <sstream>

namespace
{

template<typename Parser, typename Ast>
void parse_ast(const std::string& description,
               const Parser& parser,
               Ast& result,
               ygg::diagnostics::StringErrorHandler& error_handler,
               const char* failure_message)
{
    auto first = description.cbegin();
    if (!ygg::diagnostics::parse_full(first, description.cend(), parser, result, error_handler))
        throw ygg::diagnostics::DiagnosticContext::parse_error(error_handler, failure_message, first);
}

template<typename Parser, typename Ast>
Ast parse_ast(const std::string& description, const Parser& parser, const char* failure_message)
{
    auto result = Ast {};
    auto errors = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(description.cbegin(), description.cend(), errors);
    parse_ast(description, parser, result, error_handler, failure_message);
    return result;
}

}  // namespace

namespace runir::kr::policy::parser
{

void parse_module_ast(const std::string& description, ast::Module& result, ygg::diagnostics::StringErrorHandler& error_handler)
{ parse_ast(description, module_root_parser(), result, error_handler, "Failed to parse DL module description."); }

void parse_program_ast(const std::string& description, ast::Program& result, ygg::diagnostics::StringErrorHandler& error_handler)
{ parse_ast(description, program_root_parser(), result, error_handler, "Failed to parse DL module program description."); }

ast::Module parse_module_ast(const std::string& description)
{ return parse_ast<module_root_type, ast::Module>(description, module_root_parser(), "Failed to parse DL module description."); }

ast::Program parse_program_ast(const std::string& description)
{ return parse_ast<program_root_type, ast::Program>(description, program_root_parser(), "Failed to parse DL module program description."); }

}  // namespace runir::kr::policy::parser
