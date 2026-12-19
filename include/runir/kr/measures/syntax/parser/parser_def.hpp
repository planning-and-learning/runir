// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_SYNTAX_PARSER_PARSER_DEF_HPP_
#define RUNIR_KR_MEASURES_SYNTAX_PARSER_PARSER_DEF_HPP_

#include "runir/kr/measures/syntax/parser/ast_adapted.hpp"
#include "runir/kr/measures/syntax/parser/parser.hpp"

namespace runir::kr::measures::parser::rules
{

using namespace runir::kr::features::parser::rules;

constexpr auto nonempty_def = constructor(NonemptyTag::keyword, relation_expression);
constexpr auto count_def = constructor(CountTag::keyword, relation_expression);
/// n_min shares its keyword with arithmetic's (n_min a b): it commits only once its column, a name, has parsed.
constexpr auto min_def = context(MinTag::keyword)[(lit("(") >> keyword(MinTag::keyword) >> identifier) > relation_expression > lit(")")];

BOOST_SPIRIT_DEFINE(nonempty, count, min)

}  // namespace runir::kr::measures::parser::rules

#endif
