// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_PARSER_PARSER_DEF_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_PARSER_PARSER_DEF_HPP_

#include "runir/kr/arithmetic/syntax/parser/parser.hpp"
#include "runir/kr/atoms/syntax/parser/parser.hpp"
#include "runir/kr/description_logic/syntax/parser/parser.hpp"
#include "runir/kr/features/syntax/parser/ast_adapted.hpp"
#include "runir/kr/features/syntax/parser/parser.hpp"
#include "runir/kr/indexicals/syntax/parser/parser.hpp"
#include "runir/kr/measures/syntax/parser/parser.hpp"
#include "runir/kr/propositional/syntax/parser/parser.hpp"
#include "runir/kr/relational/expression/syntax/parser/parser.hpp"

#include <string>

namespace runir::kr::features::parser::rules
{
using boost::spirit::x3::raw;
using boost::spirit::x3::ascii::alnum;
using boost::spirit::x3::ascii::alpha;
using boost::spirit::x3::ascii::char_;

namespace description_logic = runir::kr::description_logic;
namespace indexicals = runir::kr::indexicals::parser::rules;

constexpr auto predicate_name_def = boost::spirit::x3::rule<class PredicateNameTextClass, std::string> { "predicate_name_text" } =
    raw[lexeme[((&alpha >> +(alnum | char_('-') | char_('_'))) | boost::spirit::x3::repeat(1)[char_('=')])]];
constexpr auto object_name_def = boost::spirit::x3::rule<class ObjectNameTextClass, std::string> { "object_name_text" } =
    raw[lexeme[&alpha >> +(alnum | char_('-') | char_('_'))]];
constexpr auto identifier_def = boost::spirit::x3::rule<class IdentifierTextClass, std::string> { "identifier_text" } =
    raw[lexeme[(alpha | char_('_')) >> *(alnum | char_('-') | char_('_'))]];
constexpr auto numeric_reference_def = boost::spirit::x3::rule<class NumericReferenceTextClass, ygg::uint_t> { "numeric_reference_value" } = unsigned_integer;

constexpr auto relation_name = feature_name<RelationTag>;
constexpr auto boolean_name = feature_name<runir::kr::features::BooleanTag>;
constexpr auto numerical_name = feature_name<runir::kr::features::NumericalTag>;

constexpr auto relation_name_def = context("relation feature reference")[keyword("(:relation") > identifier > lit(")")];
constexpr auto boolean_name_def = context("boolean feature reference")[keyword("(:boolean") > identifier > lit(")")];
constexpr auto numerical_name_def = context("numerical feature reference")[keyword("(:numerical") > identifier > lit(")")];

constexpr auto relation_expression_def = relation_name | runir::kr::atoms::parser::rules::atoms | description_logic::parser::rules::concept_ | description_logic::parser::rules::role
                                         | runir::kr::relational::expression::parser::rules::query
                                         | indexicals::register_ | indexicals::argument<runir::kr::features::RelationTag>;

constexpr auto boolean_expression_def = boolean_name | runir::kr::propositional::parser::rules::proposition
                                        | runir::kr::arithmetic::parser::rules::comparison | runir::kr::measures::parser::rules::nonempty
                                        | indexicals::argument<runir::kr::features::BooleanTag>;

constexpr auto numerical_expression_def = numerical_name | runir::kr::measures::parser::rules::min | runir::kr::arithmetic::parser::rules::term | runir::kr::measures::parser::rules::count
                                          | indexicals::argument<runir::kr::features::NumericalTag>;

constexpr auto relation_root = expression_root<RelationTag>;
constexpr auto boolean_root = expression_root<runir::kr::features::BooleanTag>;
constexpr auto numerical_root = expression_root<runir::kr::features::NumericalTag>;

constexpr auto relation_root_def = context("relation expression")[relation_expression > eoi];
constexpr auto boolean_root_def = context("boolean expression")[boolean_expression > eoi];
constexpr auto numerical_root_def = context("numerical expression")[numerical_expression > eoi];

constexpr auto predicate_name_string_def = boost::spirit::x3::lexeme[context("quoted predicate name")[lit('"') > predicate_name > lit('"')]];
constexpr auto object_name_string_def = boost::spirit::x3::lexeme[context("quoted object name")[lit('"') > object_name > lit('"')]];

BOOST_SPIRIT_DEFINE(predicate_name, object_name, predicate_name_string, object_name_string, identifier, numeric_reference)
BOOST_SPIRIT_DEFINE(relation_name, boolean_name, numerical_name)
BOOST_SPIRIT_DEFINE(relation_expression, boolean_expression, numerical_expression, relation_root, boolean_root, numerical_root)

}  // namespace runir::kr::features::parser::rules

#endif
