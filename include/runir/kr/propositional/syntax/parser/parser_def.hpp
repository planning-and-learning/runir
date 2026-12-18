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

/// b_eq and b_neq share their keywords with arithmetic's comparisons: they commit only once their first operand, a
/// Boolean, has parsed, so that numerical operands parse as arithmetic's.
template<typename Attribute, typename Tag>
constexpr auto comparison()
{ return boost::spirit::x3::rule<PropositionClass, Attribute> { Tag::keyword } = context(Tag::keyword)[lit("(") >> ygg::diagnostics::keyword(Tag::keyword) >> operand > operand > lit(")")]; }

constexpr auto proposition_def = rule<ast::AtomicState, AtomicStateSyntaxTag>(predicate_name_string)
                                 | rule<ast::AtomicGoal, AtomicGoalSyntaxTag>(predicate_name_string > truth_value)
                                 | rule<ast::Constant, BooleanConstantTag>(truth_value)
                                 | rule<ast::And, AndTag>(operand > operand) | rule<ast::Or, OrTag>(operand > operand)
                                 | comparison<ast::Eq, BooleanEqTag>() | comparison<ast::Ne, BooleanNeTag>()
                                 | rule<ast::Not, NotTag>(operand);

BOOST_SPIRIT_DEFINE(proposition)

}  // namespace runir::kr::propositional::parser::rules

#endif
