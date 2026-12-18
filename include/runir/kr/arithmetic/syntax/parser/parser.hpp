// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_SYNTAX_PARSER_PARSER_HPP_
#define RUNIR_KR_ARITHMETIC_SYNTAX_PARSER_PARSER_HPP_

#include "runir/kr/arithmetic/syntax/ast/ast.hpp"
#include "runir/kr/features/syntax/parser/parser.hpp"

/// The rules of arithmetic, defined and instantiated in parser_instantiations.cpp: terms and comparisons.
namespace runir::kr::arithmetic::parser::rules
{

struct TermClass : boost::spirit::x3::annotate_on_success
{
};

struct ComparisonClass : boost::spirit::x3::annotate_on_success
{
};

using term_type = boost::spirit::x3::rule<TermClass, ast::Term>;
using comparison_type = boost::spirit::x3::rule<ComparisonClass, ast::Comparison>;

BOOST_SPIRIT_DECLARE(term_type, comparison_type)

inline constexpr term_type term = "term";
inline constexpr comparison_type comparison = "comparison";

}  // namespace runir::kr::arithmetic::parser::rules

#endif
