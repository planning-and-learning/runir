// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SYNTAX_GRAMMAR_PARSER_HPP_
#define RUNIR_KR_DL_SYNTAX_GRAMMAR_PARSER_HPP_

#include "runir/kr/dl/syntax/grammar/ast/ast.hpp"
#include "runir/kr/dl/syntax/grammar/declarations.hpp"

#include <string>
#include <yggdrasil/diagnostics/declarations.hpp>
#include <tyr/formalism/planning/declarations.hpp>

namespace runir::kr::dl::grammar
{

GrammarView parse_grammar(const std::string& description, tyr::formalism::DomainView domain, ConstructorRepository& repository);

}  // namespace runir::kr::dl::grammar

/// Parsing into the abstract syntax tree; the functions above resolve it into records.
namespace runir::kr::dl::grammar::parser
{
/// The full DL syntax.
struct FullDialectTag
{
};

/// The DL syntax without transitive closures and searches (r_transitive_closure, r_reflexive_transitive_closure,
/// n_distance). The edges of n_distance are parsed in it: a search evaluates its edges per expanded vertex and computes
/// reachability itself, so a nested fixpoint or search would multiply its cost. Its sources and targets are evaluated
/// once per state, like any feature, and use the full syntax.
struct SearchFreeDialectTag
{
};

template<typename Dialect = FullDialectTag>
void parse_concept_ast(const std::string& description,
                       runir::kr::dl::grammar::ast::ConceptConstructor& result,
                       ygg::diagnostics::StringErrorHandler& error_handler);

template<typename Dialect = FullDialectTag>
runir::kr::dl::grammar::ast::ConceptConstructor parse_concept_ast(const std::string& description);

template<typename Dialect = FullDialectTag>
void parse_role_ast(const std::string& description, runir::kr::dl::grammar::ast::RoleConstructor& result, ygg::diagnostics::StringErrorHandler& error_handler);

template<typename Dialect = FullDialectTag>
runir::kr::dl::grammar::ast::RoleConstructor parse_role_ast(const std::string& description);

template<typename Dialect = FullDialectTag>
void parse_boolean_ast(const std::string& description,
                       runir::kr::dl::grammar::ast::BooleanConstructor& result,
                       ygg::diagnostics::StringErrorHandler& error_handler);

template<typename Dialect = FullDialectTag>
runir::kr::dl::grammar::ast::BooleanConstructor parse_boolean_ast(const std::string& description);

template<typename Dialect = FullDialectTag>
void parse_numerical_ast(const std::string& description,
                         runir::kr::dl::grammar::ast::NumericalConstructor& result,
                         ygg::diagnostics::StringErrorHandler& error_handler);

template<typename Dialect = FullDialectTag>
runir::kr::dl::grammar::ast::NumericalConstructor parse_numerical_ast(const std::string& description);

template<typename Dialect = FullDialectTag>
void parse_grammar_ast(const std::string& description, runir::kr::dl::grammar::ast::Grammar& result, ygg::diagnostics::StringErrorHandler& error_handler);

template<typename Dialect = FullDialectTag>
runir::kr::dl::grammar::ast::Grammar parse_grammar_ast(const std::string& description);
}  // namespace runir::kr::dl::grammar::parser

#endif
