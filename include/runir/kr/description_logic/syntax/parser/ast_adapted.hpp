// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_PARSER_AST_ADAPTED_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_PARSER_AST_ADAPTED_HPP_

#include "runir/kr/description_logic/syntax/ast/ast.hpp"

#include <boost/fusion/include/adapt_struct.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptBot)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptTop)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptAtomicState, predicate_name)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptAtomicGoal, predicate_name, polarity)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptIntersection,
                          (runir::kr::description_logic::ast::Operand, left_operand)(runir::kr::description_logic::ast::Operand, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptUnion,
                          (runir::kr::description_logic::ast::Operand, left_operand)(runir::kr::description_logic::ast::Operand, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptNegation, (runir::kr::description_logic::ast::Operand, operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptValueRestriction,
                          (runir::kr::description_logic::ast::Operand, role)(runir::kr::description_logic::ast::Operand, qualifier))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptExistentialQuantification,
                          (runir::kr::description_logic::ast::Operand, role)(runir::kr::description_logic::ast::Operand, qualifier))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptAtLeastNumberRestriction, (ygg::uint_t, n)(runir::kr::description_logic::ast::Operand, role))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptAtMostNumberRestriction, (ygg::uint_t, n)(runir::kr::description_logic::ast::Operand, role))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptExactNumberRestriction, (ygg::uint_t, n)(runir::kr::description_logic::ast::Operand, role))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptQualifiedAtLeastNumberRestriction,
                          (ygg::uint_t, n)(runir::kr::description_logic::ast::Operand, role)(runir::kr::description_logic::ast::Operand, qualifier))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptQualifiedAtMostNumberRestriction,
                          (ygg::uint_t, n)(runir::kr::description_logic::ast::Operand, role)(runir::kr::description_logic::ast::Operand, qualifier))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptQualifiedExactNumberRestriction,
                          (ygg::uint_t, n)(runir::kr::description_logic::ast::Operand, role)(runir::kr::description_logic::ast::Operand, qualifier))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptRoleValueMap,
                          (runir::kr::description_logic::ast::Operand, left_operand)(runir::kr::description_logic::ast::Operand, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptAgreement,
                          (runir::kr::description_logic::ast::Operand, left_operand)(runir::kr::description_logic::ast::Operand, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptRoleFillers, role, object_names)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptOneOf, object_names)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::ConceptNominal, object_name)

BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::RoleUniversal)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::RoleAtomicState, predicate_name)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::RoleAtomicGoal, predicate_name, polarity)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::RoleIntersection,
                          (runir::kr::description_logic::ast::Operand, left_operand)(runir::kr::description_logic::ast::Operand, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::RoleUnion,
                          (runir::kr::description_logic::ast::Operand, left_operand)(runir::kr::description_logic::ast::Operand, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::RoleComplement, (runir::kr::description_logic::ast::Operand, operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::RoleInverse, (runir::kr::description_logic::ast::Operand, operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::RoleComposition,
                          (runir::kr::description_logic::ast::Operand, left_operand)(runir::kr::description_logic::ast::Operand, right_operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::RoleTransitiveClosure, (runir::kr::description_logic::ast::Operand, operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::RoleReflexiveTransitiveClosure, (runir::kr::description_logic::ast::Operand, operand))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::RoleRestriction,
                          (runir::kr::description_logic::ast::Operand, role)(runir::kr::description_logic::ast::Operand, qualifier))
BOOST_FUSION_ADAPT_STRUCT(runir::kr::description_logic::ast::RoleIdentity, (runir::kr::description_logic::ast::Operand, operand))

#endif
