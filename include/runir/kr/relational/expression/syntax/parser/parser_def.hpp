// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_PARSER_PARSER_DEF_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_PARSER_PARSER_DEF_HPP_

#include "runir/kr/relational/expression/syntax/parser/parser.hpp"
#include "runir/kr/relational/expression/syntax/parser/ast_adapted.hpp"

namespace runir::kr::relational::expression::parser::rules
{

using namespace runir::kr::features::parser::rules;

template<typename Attribute, typename Parser>
constexpr auto rule(const char* name, const Parser& parser)
{ return boost::spirit::x3::rule<QueryClass, Attribute> { name } = parser; }

/// q_input's operand: an expression of any category (a feature name parses as a relation expression).
constexpr auto input_operand = boost::spirit::x3::rule<class InputOperandClass, ast::InputOperand> { "relation, boolean or numerical expression" } =
    relation_expression | boolean_expression | numerical_expression;

constexpr auto query_def =
    rule<ast::QueryAtomicState>("q_atomic_state", constructor("q_atomic_state", predicate_name_string > columns))
    | rule<ast::QueryAtomicGoal>("q_atomic_goal", constructor("q_atomic_goal", predicate_name_string > truth_value > columns))
    | rule<ast::QueryInput>("q_input", constructor("q_input", columns > input_operand))
    | rule<ast::QueryJoin>(QueryJoinTag::keyword, constructor(QueryJoinTag::keyword, query > query))
    | rule<ast::QueryProject>(QueryProjectTag::keyword, constructor(QueryProjectTag::keyword, columns > query))
    | rule<ast::QueryRename>(QueryRenameTag::keyword, constructor(QueryRenameTag::keyword, columns > query))
    | rule<ast::QuerySelectEqual>(QuerySelectEqualTag::keyword, constructor(QuerySelectEqualTag::keyword, identifier > identifier > query))
    | rule<ast::QuerySelectValue>(QuerySelectValueTag::keyword, constructor(QuerySelectValueTag::keyword, identifier > object_name_string > query))
    | rule<ast::QueryUnion>(QueryUnionTag::keyword, constructor(QueryUnionTag::keyword, query > query))
    | rule<ast::QueryDifference>(QueryDifferenceTag::keyword, constructor(QueryDifferenceTag::keyword, query > query))
    | rule<ast::QueryGenericJoin>(QueryGenericJoinTag::keyword,
                                  constructor(QueryGenericJoinTag::keyword, columns > columns > boost::spirit::x3::repeat(2, boost::spirit::x3::inf)[query]))
    | rule<ast::QueryEmpty>(QueryEmptyTag::keyword, constructor(QueryEmptyTag::keyword, columns));

BOOST_SPIRIT_DEFINE(query)

}  // namespace runir::kr::relational::expression::parser::rules

#endif
