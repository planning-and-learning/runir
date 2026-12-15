// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_PARSER_HPP_
#define RUNIR_KR_POLICY_SYNTAX_PARSER_HPP_

#include "runir/kr/policy/declarations.hpp"

#include <string>
#include <tyr/formalism/planning/declarations.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/diagnostics/declarations.hpp>

namespace runir::kr::policy
{

ModuleView parse_module(const std::string& description, tyr::formalism::DomainView domain, Repository& repository);

ProgramView parse_program(const std::string& description, tyr::formalism::DomainView domain, Repository& repository);

urd::Store<urd::sequence<ModuleView>>
parse_modules(const urd::Store<urd::sequence<std::string>>& descriptions, tyr::formalism::DomainView domain, Repository& repository);

}  // namespace runir::kr::policy

namespace runir::kr::policy::ast
{
struct Module;
struct Program;
}  // namespace runir::kr::policy::ast

/// Parsing into the abstract syntax tree; the functions above resolve it into records.
namespace runir::kr::policy::parser
{
ast::Module parse_module_ast(const std::string& description);
ast::Program parse_program_ast(const std::string& description);
void parse_module_ast(const std::string& description, ast::Module& result, ygg::diagnostics::StringErrorHandler& error_handler);
void parse_program_ast(const std::string& description, ast::Program& result, ygg::diagnostics::StringErrorHandler& error_handler);
}  // namespace runir::kr::policy::parser

#endif
