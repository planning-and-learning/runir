// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_PARSER_PARSER_DEF_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_PARSER_PARSER_DEF_HPP_

#include "runir/kr/propositional/syntax/parser/parser.hpp"
#include "runir/kr/propositional/syntax/parser/ast_adapted.hpp"

namespace runir::kr::propositional::parser::rules
{

using namespace runir::kr::features::parser::rules;

template<typename Attribute, typename Tag, typename Parser>
    requires boost::spirit::x3::traits::is_parser<Parser>::value
constexpr auto rule(const Parser& operands)
{ return boost::spirit::x3::rule<PropositionClass, Attribute> { Tag::keyword } = constructor(Tag::keyword, operands); }

constexpr auto operand = boolean_expression;

constexpr auto proposition_def = rule<ast::AtomicState, AtomicStateSyntaxTag>(predicate_name_string > truth_value)
                                 | rule<ast::AtomicGoal, AtomicGoalSyntaxTag>(predicate_name_string > truth_value)
                                 | rule<ast::Constant, BooleanConstantTag>(truth_value)
                                 | rule<ast::And, AndTag>(operand > operand) | rule<ast::Or, OrTag>(operand > operand)
                                 | rule<ast::Eq, BooleanEqTag>(operand > operand) | rule<ast::Ne, BooleanNeTag>(operand > operand)
                                 | rule<ast::Not, NotTag>(operand);

BOOST_SPIRIT_DEFINE(proposition)

}  // namespace runir::kr::propositional::parser::rules

#endif
