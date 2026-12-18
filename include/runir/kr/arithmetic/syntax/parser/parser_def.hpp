// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_SYNTAX_PARSER_PARSER_DEF_HPP_
#define RUNIR_KR_ARITHMETIC_SYNTAX_PARSER_PARSER_DEF_HPP_

#include "runir/kr/arithmetic/syntax/parser/ast_adapted.hpp"
#include "runir/kr/arithmetic/syntax/parser/parser.hpp"

namespace runir::kr::arithmetic::parser::rules
{

// NOLINTBEGIN(misc-redundant-expression): X3's `a > a` expects the parser a twice; it compares nothing.

using namespace runir::kr::features::parser::rules;

template<typename ID, typename Tag, typename Attribute = ast::Binary<Tag>, typename Parser>
    requires boost::spirit::x3::traits::is_parser<Parser>::value
constexpr auto rule(const Parser& operands)
{ return boost::spirit::x3::rule<ID, Attribute> { Tag::keyword } = constructor(Tag::keyword, operands); }

constexpr auto operands = numerical_expression > numerical_expression;

constexpr auto term_def = rule<TermClass, NumericalConstantTag, ast::Constant>(unsigned_integer) | rule<TermClass, AddTag>(operands)
                          | rule<TermClass, SubTag>(operands) | rule<TermClass, MulTag>(operands) | rule<TermClass, DivTag>(operands)
                          | rule<TermClass, MinTag>(operands) | rule<TermClass, MaxTag>(operands);

constexpr auto comparison_def = rule<ComparisonClass, NumericalEqTag>(operands) | rule<ComparisonClass, NumericalNeTag>(operands)
                                | rule<ComparisonClass, NumericalLtTag>(operands) | rule<ComparisonClass, NumericalLeTag>(operands)
                                | rule<ComparisonClass, NumericalGtTag>(operands) | rule<ComparisonClass, NumericalGeTag>(operands);

BOOST_SPIRIT_DEFINE(term, comparison)

// NOLINTEND(misc-redundant-expression)

}  // namespace runir::kr::arithmetic::parser::rules

#endif
