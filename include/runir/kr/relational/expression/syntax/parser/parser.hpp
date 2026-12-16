// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_PARSER_PARSER_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_PARSER_PARSER_HPP_

#include "runir/kr/features/syntax/parser/parser.hpp"
#include "runir/kr/relational/expression/syntax/ast/ast.hpp"

/// The rules of relational expressions, defined and instantiated in parser_instantiations.cpp: queries.
namespace runir::kr::relational::expression::parser::rules
{

struct QueryClass : boost::spirit::x3::annotate_on_success
{
};

using query_type = boost::spirit::x3::rule<QueryClass, ast::Query>;
BOOST_SPIRIT_DECLARE(query_type)

inline constexpr query_type query = "query";

}  // namespace runir::kr::relational::expression::parser::rules

#endif
