// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DL_PARSER_PARSER_HPP_
#define RUNIR_KR_POLICY_DL_PARSER_PARSER_HPP_

#include "runir/kr/parser/declarations.hpp"
#include "runir/kr/policy/dl/ast/ast_adapted.hpp"

#include <string>
#include <vector>

namespace runir::kr::policy::dl::parser
{

ast::Module parse_module_ast(const std::string& description);
ast::Program parse_program_ast(const std::string& description);
void parse_module_ast(const std::string& description, ast::Module& result, runir::kr::parser::ErrorHandlerType& error_handler);
void parse_program_ast(const std::string& description, ast::Program& result, runir::kr::parser::ErrorHandlerType& error_handler);

}  // namespace runir::kr::policy::dl::parser

#endif
