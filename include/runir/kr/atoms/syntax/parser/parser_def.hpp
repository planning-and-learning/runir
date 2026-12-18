// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ATOMS_SYNTAX_PARSER_PARSER_DEF_HPP_
#define RUNIR_KR_ATOMS_SYNTAX_PARSER_PARSER_DEF_HPP_

#include "runir/kr/atoms/syntax/parser/ast_adapted.hpp"
#include "runir/kr/atoms/syntax/parser/parser.hpp"

namespace runir::kr::atoms::parser::rules
{

using namespace runir::kr::features::parser::rules;

template<typename Attribute, typename Tag, typename Parser>
    requires boost::spirit::x3::traits::is_parser<Parser>::value
constexpr auto rule(const Parser& operands)
{ return boost::spirit::x3::rule<AtomsClass, Attribute> { Tag::keyword } = constructor(Tag::keyword, operands); }

constexpr auto atoms_def = rule<ast::AtomicState, AtomicStateSyntaxTag>(predicate_name_string)
                           | rule<ast::AtomicGoal, AtomicGoalSyntaxTag>(predicate_name_string > truth_value);

BOOST_SPIRIT_DEFINE(atoms)

}  // namespace runir::kr::atoms::parser::rules

#endif
