// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ATOMS_SYNTAX_AST_AST_HPP_
#define RUNIR_KR_ATOMS_SYNTAX_AST_AST_HPP_

#include "runir/kr/atoms/declarations.hpp"
#include "runir/kr/features/syntax/ast/ast_fwd.hpp"

#include <boost/spirit/home/x3/support/ast/position_tagged.hpp>

/// The abstract syntax of atoms: the atoms of a predicate in the state, or in the goal of a polarity.
namespace runir::kr::atoms::ast
{
using runir::kr::features::ast::Identifier;
using runir::kr::features::ast::PositionedVariant;

/// q_atomic_goal: the goal has positive and negative atoms.
template<typename SyntaxTag>
struct Atom : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
    bool polarity = false;
};

/// q_atomic_state: the state's atoms.
template<>
struct Atom<AtomicStateSyntaxTag> : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
};

using AtomicState = Atom<AtomicStateSyntaxTag>;
using AtomicGoal = Atom<AtomicGoalSyntaxTag>;

struct Atoms : PositionedVariant<AtomicState, AtomicGoal>
{
    using Base = PositionedVariant<AtomicState, AtomicGoal>;
    using Base::Base;
    using Base::operator=;
};

}  // namespace runir::kr::atoms::ast

#endif
