// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_PARSER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_PARSER_HPP_

#include "runir/kr/description_logic/syntax/grammar/ast/ast.hpp"
#include "runir/kr/description_logic/syntax/grammar/declarations.hpp"

#include <string>
#include <yggdrasil/diagnostics/declarations.hpp>
#include <tyr/formalism/planning/declarations.hpp>

namespace runir::kr::description_logic::grammar
{

GrammarView parse_grammar(const std::string& description, tyr::formalism::DomainView domain, Repository& repository);

}  // namespace runir::kr::description_logic::grammar

/// Parsing into the abstract syntax tree; the functions above resolve it into records.
namespace runir::kr::description_logic::grammar::parser
{
/// The full DL syntax.
struct FullDialectTag
{
};

template<typename Dialect = FullDialectTag>
void parse_concept_ast(const std::string& description,
                       runir::kr::description_logic::grammar::ast::ConceptConstructor& result,
                       ygg::diagnostics::StringErrorHandler& error_handler);

template<typename Dialect = FullDialectTag>
runir::kr::description_logic::grammar::ast::ConceptConstructor parse_concept_ast(const std::string& description);

template<typename Dialect = FullDialectTag>
void parse_role_ast(const std::string& description, runir::kr::description_logic::grammar::ast::RoleConstructor& result, ygg::diagnostics::StringErrorHandler& error_handler);

template<typename Dialect = FullDialectTag>
runir::kr::description_logic::grammar::ast::RoleConstructor parse_role_ast(const std::string& description);

template<typename Dialect = FullDialectTag>
void parse_boolean_ast(const std::string& description,
                       runir::kr::description_logic::grammar::ast::BooleanConstructor& result,
                       ygg::diagnostics::StringErrorHandler& error_handler);

template<typename Dialect = FullDialectTag>
runir::kr::description_logic::grammar::ast::BooleanConstructor parse_boolean_ast(const std::string& description);

template<typename Dialect = FullDialectTag>
void parse_numerical_ast(const std::string& description,
                         runir::kr::description_logic::grammar::ast::NumericalConstructor& result,
                         ygg::diagnostics::StringErrorHandler& error_handler);

template<typename Dialect = FullDialectTag>
runir::kr::description_logic::grammar::ast::NumericalConstructor parse_numerical_ast(const std::string& description);

template<typename Dialect = FullDialectTag>
void parse_grammar_ast(const std::string& description, runir::kr::description_logic::grammar::ast::Grammar& result, ygg::diagnostics::StringErrorHandler& error_handler);

template<typename Dialect = FullDialectTag>
runir::kr::description_logic::grammar::ast::Grammar parse_grammar_ast(const std::string& description);
}  // namespace runir::kr::description_logic::grammar::parser

#endif
