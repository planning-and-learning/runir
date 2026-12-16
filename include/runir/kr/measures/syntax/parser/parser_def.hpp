// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_SYNTAX_PARSER_PARSER_DEF_HPP_
#define RUNIR_KR_MEASURES_SYNTAX_PARSER_PARSER_DEF_HPP_

#include "runir/kr/measures/syntax/parser/parser.hpp"
#include "runir/kr/measures/syntax/parser/ast_adapted.hpp"

namespace runir::kr::measures::parser::rules
{

using namespace runir::kr::features::parser::rules;

constexpr auto nonempty_def = constructor(NonemptyTag::keyword, relation_expression);
constexpr auto count_def = constructor(CountTag::keyword, relation_expression);

BOOST_SPIRIT_DEFINE(nonempty, count)

}  // namespace runir::kr::measures::parser::rules

#endif
