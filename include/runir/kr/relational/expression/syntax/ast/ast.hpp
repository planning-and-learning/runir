// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_AST_AST_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_AST_AST_HPP_

#include "runir/kr/features/syntax/ast/ast_fwd.hpp"
#include "runir/kr/relational/expression/declarations.hpp"

#include <boost/spirit/home/x3/support/ast/position_tagged.hpp>
#include <boost/spirit/home/x3/support/ast/variant.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

/// The abstract syntax of relational expressions: queries over the state, the goal and features of other languages
/// (q_input: an expression of any language and category).
namespace runir::kr::relational::expression::ast
{
using runir::kr::features::ast::Identifier;
using runir::kr::features::ast::PositionedVariant;
using Columns = urd::Store<urd::sequence<Identifier>>;

struct Query;

struct QueryAtomicState : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
    Columns columns;
};

struct QueryAtomicGoal : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
    bool polarity = false;
    Columns columns;
};

/// q_input: an expression of any category read into columns; a feature name parses as a relation expression and
/// resolves to its feature, whatever its category.
struct InputOperand :
    PositionedVariant<runir::kr::features::ast::RelationOperand, runir::kr::features::ast::BooleanOperand, runir::kr::features::ast::NumericalOperand>
{
    using Base = PositionedVariant<runir::kr::features::ast::RelationOperand, runir::kr::features::ast::BooleanOperand, runir::kr::features::ast::NumericalOperand>;
    using Base::Base;
    using Base::operator=;
};

struct QueryInput : boost::spirit::x3::position_tagged
{
    Columns columns;
    InputOperand operand;
};

template<typename Tag>
struct QueryBinary : boost::spirit::x3::position_tagged
{
    boost::spirit::x3::forward_ast<Query> left_operand;
    boost::spirit::x3::forward_ast<Query> right_operand;
};

using QueryJoin = QueryBinary<QueryJoinTag>;
using QueryUnion = QueryBinary<QueryUnionTag>;
using QueryDifference = QueryBinary<QueryDifferenceTag>;

template<typename Tag>
struct QueryColumns : boost::spirit::x3::position_tagged
{
    Columns columns;
    boost::spirit::x3::forward_ast<Query> operand;
};

using QueryProject = QueryColumns<QueryProjectTag>;
using QueryRename = QueryColumns<QueryRenameTag>;

struct QuerySelectEqual : boost::spirit::x3::position_tagged
{
    Identifier left_column;
    Identifier right_column;
    boost::spirit::x3::forward_ast<Query> operand;
};

struct QuerySelectValue : boost::spirit::x3::position_tagged
{
    Identifier column;
    Identifier object_name;
    boost::spirit::x3::forward_ast<Query> operand;
};

struct QueryGenericJoin : boost::spirit::x3::position_tagged
{
    Columns variable_order;
    Columns output_order;
    urd::Store<urd::sequence<boost::spirit::x3::forward_ast<Query>>> args;
};

struct QueryEmpty : boost::spirit::x3::position_tagged
{
    Columns columns;
};

struct Query :
    PositionedVariant<QueryAtomicState,
                      QueryAtomicGoal,
                      QueryInput,
                      QueryJoin,
                      QueryProject,
                      QueryRename,
                      QuerySelectEqual,
                      QuerySelectValue,
                      QueryUnion,
                      QueryDifference,
                      QueryGenericJoin,
                      QueryEmpty>
{
    using Base = PositionedVariant<QueryAtomicState,
                                   QueryAtomicGoal,
                                   QueryInput,
                                   QueryJoin,
                                   QueryProject,
                                   QueryRename,
                                   QuerySelectEqual,
                                   QuerySelectValue,
                                   QueryUnion,
                                   QueryDifference,
                                   QueryGenericJoin,
                                   QueryEmpty>;
    using Base::Base;
    using Base::operator=;
};

}  // namespace runir::kr::relational::expression::ast

#endif
