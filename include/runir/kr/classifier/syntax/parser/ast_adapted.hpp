// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_SYNTAX_PARSER_AST_ADAPTED_HPP_
#define RUNIR_KR_CLASSIFIER_SYNTAX_PARSER_AST_ADAPTED_HPP_

#include "runir/kr/classifier/syntax/ast/ast.hpp"

#include <boost/fusion/include/adapt_struct.hpp>

BOOST_FUSION_ADAPT_STRUCT(runir::kr::classifier::ast::BooleanFeature, symbol, feature)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::classifier::ast::PositiveLiteral, symbol)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::classifier::ast::NegativeLiteral, symbol)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::classifier::ast::Conjunction, literals)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::classifier::ast::Disjunction, clauses)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::classifier::ast::Classifier, symbol, features, expression)

#endif
