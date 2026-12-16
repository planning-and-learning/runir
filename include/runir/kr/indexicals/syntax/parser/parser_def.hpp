// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_SYNTAX_PARSER_PARSER_DEF_HPP_
#define RUNIR_KR_INDEXICALS_SYNTAX_PARSER_PARSER_DEF_HPP_

#include "runir/kr/indexicals/syntax/parser/parser.hpp"
#include "runir/kr/indexicals/syntax/parser/ast_adapted.hpp"

namespace runir::kr::indexicals::parser::rules
{

using namespace runir::kr::features::parser::rules;
using runir::kr::features::BooleanTag;
using runir::kr::features::NumericalTag;
using runir::kr::features::RelationTag;

constexpr auto reference = boost::spirit::x3::rule<class ReferenceClass, ast::Reference> { "reference" } = numeric_reference | identifier;

constexpr auto register__def = constructor(RegisterSyntaxTag::keyword, reference);
constexpr auto relation_argument_def = constructor(ArgumentSyntaxTag::keyword, reference);
constexpr auto boolean_argument_def = constructor(ArgumentSyntaxTag::keyword, reference);
constexpr auto numerical_argument_def = constructor(ArgumentSyntaxTag::keyword, reference);

constexpr auto relation_argument = argument<RelationTag>;
constexpr auto boolean_argument = argument<BooleanTag>;
constexpr auto numerical_argument = argument<NumericalTag>;

BOOST_SPIRIT_DEFINE(register_, relation_argument, boolean_argument, numerical_argument)

}  // namespace runir::kr::indexicals::parser::rules

#endif
