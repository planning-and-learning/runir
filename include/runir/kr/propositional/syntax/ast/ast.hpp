// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_AST_AST_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_AST_AST_HPP_

#include "runir/kr/features/syntax/ast/ast_fwd.hpp"
#include "runir/kr/propositional/declarations.hpp"

#include <boost/spirit/home/x3/support/ast/position_tagged.hpp>
#include <boost/spirit/home/x3/support/ast/variant.hpp>

/// The abstract syntax of propositional logic: atoms over nullary predicates, constants, connectives and comparisons of
/// truth values. An operand is a Boolean expression of any language (features/syntax/ast/ast.hpp); the parser of a
/// feature reads one of another language, or a feature name, as an input.
namespace runir::kr::propositional::ast
{
using runir::kr::features::ast::Identifier;
using runir::kr::features::ast::PositionedVariant;
using Operand = runir::kr::features::ast::BooleanOperand;

/// b_atomic_goal: the goal has positive and negative atoms.
template<typename SyntaxTag>
struct Atom : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
    bool polarity = false;
};

/// b_atomic_state: no polarity (b_not negates).
template<>
struct Atom<AtomicStateSyntaxTag> : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
};

using AtomicState = Atom<AtomicStateSyntaxTag>;
using AtomicGoal = Atom<AtomicGoalSyntaxTag>;

struct Constant : boost::spirit::x3::position_tagged
{
    bool value = false;
};

/// b_and, b_or, b_eq and b_neq.
template<typename Tag>
struct Binary : boost::spirit::x3::position_tagged
{
    Operand left_operand;
    Operand right_operand;
};

using And = Binary<AndTag>;
using Or = Binary<OrTag>;
using Eq = Binary<BooleanEqTag>;
using Ne = Binary<BooleanNeTag>;

struct Not : boost::spirit::x3::position_tagged
{
    Operand operand;
};

struct Proposition : PositionedVariant<AtomicState, AtomicGoal, Constant, And, Or, Eq, Ne, Not>
{
    using Base = PositionedVariant<AtomicState, AtomicGoal, Constant, And, Or, Eq, Ne, Not>;
    using Base::Base;
    using Base::operator=;
};

}  // namespace runir::kr::propositional::ast

#endif
