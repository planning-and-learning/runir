// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/dl/syntax/grammar/parser.hpp"

#include "kr/dl/syntax/grammar/parser/parse.hpp"
#include "kr/dl/syntax/grammar/parser/parsers.hpp"

namespace runir::kr::dl::grammar::parser
{

template<typename Dialect>
void parse_concept_ast(const std::string& description,
                       runir::kr::dl::grammar::ast::ConceptConstructor& result,
                       ygg::diagnostics::StringErrorHandler& error_handler)
{ parse_ast(description, concept_root_parser<Dialect>(), result, error_handler, "Failed to parse DL concept description."); }

template<typename Dialect>
runir::kr::dl::grammar::ast::ConceptConstructor parse_concept_ast(const std::string& description)
{ return parse_ast<runir::kr::dl::grammar::ast::ConceptConstructor>(description, concept_root_parser<Dialect>(), "Failed to parse DL concept description."); }

template<typename Dialect>
void parse_role_ast(const std::string& description, runir::kr::dl::grammar::ast::RoleConstructor& result, ygg::diagnostics::StringErrorHandler& error_handler)
{ parse_ast(description, role_root_parser<Dialect>(), result, error_handler, "Failed to parse DL role description."); }

template<typename Dialect>
runir::kr::dl::grammar::ast::RoleConstructor parse_role_ast(const std::string& description)
{ return parse_ast<runir::kr::dl::grammar::ast::RoleConstructor>(description, role_root_parser<Dialect>(), "Failed to parse DL role description."); }

template<typename Dialect>
void parse_boolean_ast(const std::string& description,
                       runir::kr::dl::grammar::ast::BooleanConstructor& result,
                       ygg::diagnostics::StringErrorHandler& error_handler)
{ parse_ast(description, boolean_root_parser<Dialect>(), result, error_handler, "Failed to parse DL boolean description."); }

template<typename Dialect>
runir::kr::dl::grammar::ast::BooleanConstructor parse_boolean_ast(const std::string& description)
{ return parse_ast<runir::kr::dl::grammar::ast::BooleanConstructor>(description, boolean_root_parser<Dialect>(), "Failed to parse DL boolean description."); }

template<typename Dialect>
void parse_numerical_ast(const std::string& description,
                         runir::kr::dl::grammar::ast::NumericalConstructor& result,
                         ygg::diagnostics::StringErrorHandler& error_handler)
{ parse_ast(description, numerical_root_parser<Dialect>(), result, error_handler, "Failed to parse DL numerical description."); }

template<typename Dialect>
runir::kr::dl::grammar::ast::NumericalConstructor parse_numerical_ast(const std::string& description)
{
    return parse_ast<runir::kr::dl::grammar::ast::NumericalConstructor>(description,
                                                                        numerical_root_parser<Dialect>(),
                                                                        "Failed to parse DL numerical description.");
}

template<typename Dialect>
void parse_grammar_ast(const std::string& description, runir::kr::dl::grammar::ast::Grammar& result, ygg::diagnostics::StringErrorHandler& error_handler)
{ parse_ast(description, grammar_root_parser<Dialect>(), result, error_handler, "Failed to parse grammar description."); }

template<typename Dialect>
runir::kr::dl::grammar::ast::Grammar parse_grammar_ast(const std::string& description)
{ return parse_ast<runir::kr::dl::grammar::ast::Grammar>(description, grammar_root_parser<Dialect>(), "Failed to parse grammar description."); }

template void parse_concept_ast<FullDialectTag>(const std::string&, ast::ConceptConstructor&, ygg::diagnostics::StringErrorHandler&);
template ast::ConceptConstructor parse_concept_ast<FullDialectTag>(const std::string&);
template void parse_role_ast<FullDialectTag>(const std::string&, ast::RoleConstructor&, ygg::diagnostics::StringErrorHandler&);
template ast::RoleConstructor parse_role_ast<FullDialectTag>(const std::string&);
template void parse_boolean_ast<FullDialectTag>(const std::string&, ast::BooleanConstructor&, ygg::diagnostics::StringErrorHandler&);
template ast::BooleanConstructor parse_boolean_ast<FullDialectTag>(const std::string&);
template void parse_numerical_ast<FullDialectTag>(const std::string&, ast::NumericalConstructor&, ygg::diagnostics::StringErrorHandler&);
template ast::NumericalConstructor parse_numerical_ast<FullDialectTag>(const std::string&);
template void parse_grammar_ast<FullDialectTag>(const std::string&, ast::Grammar&, ygg::diagnostics::StringErrorHandler&);
template ast::Grammar parse_grammar_ast<FullDialectTag>(const std::string&);

template void parse_concept_ast<SearchFreeDialectTag>(const std::string&, ast::ConceptConstructor&, ygg::diagnostics::StringErrorHandler&);
template ast::ConceptConstructor parse_concept_ast<SearchFreeDialectTag>(const std::string&);
template void parse_role_ast<SearchFreeDialectTag>(const std::string&, ast::RoleConstructor&, ygg::diagnostics::StringErrorHandler&);
template ast::RoleConstructor parse_role_ast<SearchFreeDialectTag>(const std::string&);
template void parse_boolean_ast<SearchFreeDialectTag>(const std::string&, ast::BooleanConstructor&, ygg::diagnostics::StringErrorHandler&);
template ast::BooleanConstructor parse_boolean_ast<SearchFreeDialectTag>(const std::string&);
template void parse_numerical_ast<SearchFreeDialectTag>(const std::string&, ast::NumericalConstructor&, ygg::diagnostics::StringErrorHandler&);
template ast::NumericalConstructor parse_numerical_ast<SearchFreeDialectTag>(const std::string&);
template void parse_grammar_ast<SearchFreeDialectTag>(const std::string&, ast::Grammar&, ygg::diagnostics::StringErrorHandler&);
template ast::Grammar parse_grammar_ast<SearchFreeDialectTag>(const std::string&);

}  // namespace runir::kr::dl::grammar::parser
