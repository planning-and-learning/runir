// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_SYNTAX_PARSER_PARSER_HPP_
#define RUNIR_KR_MEASURES_SYNTAX_PARSER_PARSER_HPP_

#include "runir/kr/features/syntax/parser/parser.hpp"
#include "runir/kr/measures/syntax/ast/ast.hpp"

/// The rules of measures, defined and instantiated in parser_instantiations.cpp: b_nonempty, n_count and n_min.
namespace runir::kr::measures::parser::rules
{

template<typename Tag>
struct MeasureClass : boost::spirit::x3::annotate_on_success
{
};

template<typename Tag>
using measure_type = boost::spirit::x3::rule<MeasureClass<Tag>, ast::Measure<Tag>>;

BOOST_SPIRIT_DECLARE(measure_type<NonemptyTag>, measure_type<CountTag>, measure_type<MinTag>)

inline constexpr measure_type<NonemptyTag> nonempty = "nonempty";
inline constexpr measure_type<CountTag> count = "count";
inline constexpr measure_type<MinTag> min = "min";

}  // namespace runir::kr::measures::parser::rules

#endif
