// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_PARSER_AST_ADAPTED_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_PARSER_AST_ADAPTED_HPP_

#include "runir/kr/relational/expression/syntax/ast/ast.hpp"

#include <boost/fusion/include/adapt_struct.hpp>

BOOST_FUSION_ADAPT_STRUCT(runir::kr::relational::expression::ast::QueryAtomicState, predicate_name, columns)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::relational::expression::ast::QueryAtomicGoal, predicate_name, polarity, columns)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::relational::expression::ast::QueryInput, columns, operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::relational::expression::ast::QueryJoin, left_operand, right_operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::relational::expression::ast::QueryUnion, left_operand, right_operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::relational::expression::ast::QueryDifference, left_operand, right_operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::relational::expression::ast::QueryProject, columns, operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::relational::expression::ast::QueryRename, columns, operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::relational::expression::ast::QuerySelectEqual, left_column, right_column, operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::relational::expression::ast::QuerySelectValue, column, object_name, operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::relational::expression::ast::QueryGenericJoin, variable_order, output_order, args)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::relational::expression::ast::QueryEmpty, columns)

#endif
