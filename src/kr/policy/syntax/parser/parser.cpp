// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/syntax/parser/parser_def.hpp"

namespace runir::kr::policy::parser::rules
{

using iterator_type = ygg::diagnostics::StringIterator;
using context_type = ygg::diagnostics::StringParserContext;

BOOST_SPIRIT_INSTANTIATE(module_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(program_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(module_root_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(program_root_type, iterator_type, context_type)

}  // namespace runir::kr::policy::parser::rules

namespace runir::kr::policy::parser
{

rules::module_root_type const& module_root() { return rules::module_root; }

rules::program_root_type const& program_root() { return rules::program_root; }

void parse_module_ast(const std::string& description, ast::Module& result, ygg::diagnostics::StringErrorHandler& error_handler)
{ runir::kr::features::parser::parse_description(description, module_root(), result, error_handler, "Failed to parse DL module description."); }

void parse_program_ast(const std::string& description, ast::Program& result, ygg::diagnostics::StringErrorHandler& error_handler)
{ runir::kr::features::parser::parse_description(description, program_root(), result, error_handler, "Failed to parse DL module program description."); }

ast::Module parse_module_ast(const std::string& description)
{ return runir::kr::features::parser::parse_description<ast::Module>(description, module_root(), "Failed to parse DL module description."); }

ast::Program parse_program_ast(const std::string& description)
{ return runir::kr::features::parser::parse_description<ast::Program>(description, program_root(), "Failed to parse DL module program description."); }

}  // namespace runir::kr::policy::parser
