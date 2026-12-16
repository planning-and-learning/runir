// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_AST_AST_ADAPTED_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_AST_AST_ADAPTED_HPP_

#include "runir/kr/description_logic/syntax/grammar/ast/ast.hpp"

#include <boost/fusion/include/adapt_struct.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::QueryAtomicState, predicate_name, columns)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::QueryAtomicGoal, predicate_name, polarity, columns)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::QueryConcept, columns, operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::QueryRole, columns, operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::QueryJoin, left_operand, right_operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::QueryUnion, left_operand, right_operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::QueryDifference, left_operand, right_operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::QueryProject, columns, operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::QueryRename, columns, operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::QuerySelectEqual, left_column, right_column, operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::QuerySelectValue, column, object_name, operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::QueryGenericJoin, variable_order, output_order, args)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::QueryEmpty, columns)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptProject, columns, operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleProject, columns, operand)

BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::description_logic::grammar::ast::NonTerminal) (Category), name)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::FeatureName, name)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::description_logic::grammar::ast::DerivationRule) (Category), lhs, rhs)

BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptBot)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptTop)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptAtomicState, predicate_name)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptAtomicGoal, predicate_name, polarity)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptIntersection,
                          (runir::kr::description_logic::grammar::ast::ConceptChoice, left_operand)(runir::kr::description_logic::grammar::ast::ConceptChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptUnion,
                          (runir::kr::description_logic::grammar::ast::ConceptChoice, left_operand)(runir::kr::description_logic::grammar::ast::ConceptChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptNegation, (runir::kr::description_logic::grammar::ast::ConceptChoice, operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptValueRestriction,
                          (runir::kr::description_logic::grammar::ast::RoleChoice, role)(runir::kr::description_logic::grammar::ast::ConceptChoice, qualifier))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptExistentialQuantification,
                          (runir::kr::description_logic::grammar::ast::RoleChoice, role)(runir::kr::description_logic::grammar::ast::ConceptChoice, qualifier))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptAtLeastNumberRestriction, (ygg::uint_t, n)(runir::kr::description_logic::grammar::ast::RoleChoice, role))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptAtMostNumberRestriction, (ygg::uint_t, n)(runir::kr::description_logic::grammar::ast::RoleChoice, role))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptExactNumberRestriction, (ygg::uint_t, n)(runir::kr::description_logic::grammar::ast::RoleChoice, role))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptQualifiedAtLeastNumberRestriction,
                          (ygg::uint_t, n)(runir::kr::description_logic::grammar::ast::RoleChoice, role)(runir::kr::description_logic::grammar::ast::ConceptChoice, qualifier))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptQualifiedAtMostNumberRestriction,
                          (ygg::uint_t, n)(runir::kr::description_logic::grammar::ast::RoleChoice, role)(runir::kr::description_logic::grammar::ast::ConceptChoice, qualifier))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptQualifiedExactNumberRestriction,
                          (ygg::uint_t, n)(runir::kr::description_logic::grammar::ast::RoleChoice, role)(runir::kr::description_logic::grammar::ast::ConceptChoice, qualifier))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptRoleValueMap,
                          (runir::kr::description_logic::grammar::ast::RoleChoice, left_operand)(runir::kr::description_logic::grammar::ast::RoleChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptAgreement,
                          (runir::kr::description_logic::grammar::ast::RoleChoice, left_operand)(runir::kr::description_logic::grammar::ast::RoleChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptRoleFillers, role, object_names)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptOneOf, object_names)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptNominal, object_name)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptRegister, slot)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::ConceptArgument, argument)

BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleUniversal)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleAtomicState, predicate_name)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleAtomicGoal, predicate_name, polarity)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleIntersection,
                          (runir::kr::description_logic::grammar::ast::RoleChoice, left_operand)(runir::kr::description_logic::grammar::ast::RoleChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleUnion,
                          (runir::kr::description_logic::grammar::ast::RoleChoice, left_operand)(runir::kr::description_logic::grammar::ast::RoleChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleComplement, (runir::kr::description_logic::grammar::ast::RoleChoice, operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleInverse, (runir::kr::description_logic::grammar::ast::RoleChoice, operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleComposition,
                          (runir::kr::description_logic::grammar::ast::RoleChoice, left_operand)(runir::kr::description_logic::grammar::ast::RoleChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleTransitiveClosure, (runir::kr::description_logic::grammar::ast::RoleChoice, operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleReflexiveTransitiveClosure, (runir::kr::description_logic::grammar::ast::RoleChoice, operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleRestriction,
                          (runir::kr::description_logic::grammar::ast::RoleChoice, role)(runir::kr::description_logic::grammar::ast::ConceptChoice, qualifier))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleIdentity, (runir::kr::description_logic::grammar::ast::ConceptChoice, operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleRegister, slot)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::RoleArgument, argument)

BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::BooleanAtomicState, predicate_name, polarity)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::BooleanAtomicGoal, predicate_name, polarity)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::BooleanNonempty, (runir::kr::description_logic::grammar::ast::ConstructorOrNonTerminalVariant, operand))

BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalCount, (runir::kr::description_logic::grammar::ast::ConstructorOrNonTerminalVariant, operand))

BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::Grammar, (urd::Store<urd::sequence<runir::kr::description_logic::grammar::ast::DerivationRuleVariant>>, rules))

// Boolean comparisons (two boolean choices).
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::BooleanEq,
                          (runir::kr::description_logic::grammar::ast::BooleanChoice, left_operand)(runir::kr::description_logic::grammar::ast::BooleanChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::BooleanNeq,
                          (runir::kr::description_logic::grammar::ast::BooleanChoice, left_operand)(runir::kr::description_logic::grammar::ast::BooleanChoice, right_operand))

// Numerical comparisons (two numerical choices) -> Boolean.
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalEq,
                          (runir::kr::description_logic::grammar::ast::NumericalChoice, left_operand)(runir::kr::description_logic::grammar::ast::NumericalChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalNeq,
                          (runir::kr::description_logic::grammar::ast::NumericalChoice, left_operand)(runir::kr::description_logic::grammar::ast::NumericalChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalLt,
                          (runir::kr::description_logic::grammar::ast::NumericalChoice, left_operand)(runir::kr::description_logic::grammar::ast::NumericalChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalLe,
                          (runir::kr::description_logic::grammar::ast::NumericalChoice, left_operand)(runir::kr::description_logic::grammar::ast::NumericalChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalGt,
                          (runir::kr::description_logic::grammar::ast::NumericalChoice, left_operand)(runir::kr::description_logic::grammar::ast::NumericalChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalGe,
                          (runir::kr::description_logic::grammar::ast::NumericalChoice, left_operand)(runir::kr::description_logic::grammar::ast::NumericalChoice, right_operand))

// Constants.
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::BooleanConstant, (bool, value))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalConstant, (ygg::uint_t, value))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalArgument, argument)

// Numerical binary operators (two numerical choices) -> Numerical.
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalAdd,
                          (runir::kr::description_logic::grammar::ast::NumericalChoice, left_operand)(runir::kr::description_logic::grammar::ast::NumericalChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalSub,
                          (runir::kr::description_logic::grammar::ast::NumericalChoice, left_operand)(runir::kr::description_logic::grammar::ast::NumericalChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalMul,
                          (runir::kr::description_logic::grammar::ast::NumericalChoice, left_operand)(runir::kr::description_logic::grammar::ast::NumericalChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalDiv,
                          (runir::kr::description_logic::grammar::ast::NumericalChoice, left_operand)(runir::kr::description_logic::grammar::ast::NumericalChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalMin,
                          (runir::kr::description_logic::grammar::ast::NumericalChoice, left_operand)(runir::kr::description_logic::grammar::ast::NumericalChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::NumericalMax,
                          (runir::kr::description_logic::grammar::ast::NumericalChoice, left_operand)(runir::kr::description_logic::grammar::ast::NumericalChoice, right_operand))

// Logical operators.
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::BooleanAnd,
                          (runir::kr::description_logic::grammar::ast::BooleanChoice, left_operand)(runir::kr::description_logic::grammar::ast::BooleanChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::BooleanOr,
                          (runir::kr::description_logic::grammar::ast::BooleanChoice, left_operand)(runir::kr::description_logic::grammar::ast::BooleanChoice, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::BooleanNot, (runir::kr::description_logic::grammar::ast::BooleanChoice, operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::grammar::ast::BooleanArgument, argument)

#endif
