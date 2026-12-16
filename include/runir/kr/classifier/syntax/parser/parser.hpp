// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_SYNTAX_PARSER_PARSER_HPP_
#define RUNIR_KR_CLASSIFIER_SYNTAX_PARSER_PARSER_HPP_

#include "runir/kr/features/syntax/parser/parser.hpp"
#include "runir/kr/classifier/syntax/ast/ast.hpp"

#include <boost/spirit/home/x3.hpp>

namespace runir::kr::classifier::parser
{
namespace rules
{

struct IdentifierClass;
struct BooleanFeatureClass;
struct PositiveLiteralClass;
struct NegativeLiteralClass;
struct LiteralClass;
struct ConjunctionClass;
struct DisjunctionClass;
struct ClassifierClass;
struct ClassifierRootClass;

using identifier_type = boost::spirit::x3::rule<IdentifierClass, runir::kr::features::ast::Identifier>;
using boolean_feature_type = boost::spirit::x3::rule<BooleanFeatureClass, ast::BooleanFeature>;
using positive_literal_type = boost::spirit::x3::rule<PositiveLiteralClass, ast::PositiveLiteral>;
using negative_literal_type = boost::spirit::x3::rule<NegativeLiteralClass, ast::NegativeLiteral>;
using literal_type = boost::spirit::x3::rule<LiteralClass, ast::Literal>;
using conjunction_type = boost::spirit::x3::rule<ConjunctionClass, ast::Conjunction>;
using disjunction_type = boost::spirit::x3::rule<DisjunctionClass, ast::Disjunction>;
using classifier_type = boost::spirit::x3::rule<ClassifierClass, ast::Classifier>;
using classifier_root_type = boost::spirit::x3::rule<ClassifierRootClass, ast::Classifier>;

BOOST_SPIRIT_DECLARE(boolean_feature_type,
                     positive_literal_type,
                     negative_literal_type,
                     literal_type,
                     conjunction_type,
                     disjunction_type,
                     classifier_type,
                     classifier_root_type)

}

rules::classifier_root_type const& classifier_root();

ast::Classifier parse_classifier_ast(const std::string& description);

}  // namespace runir::kr::classifier::parser

#endif
