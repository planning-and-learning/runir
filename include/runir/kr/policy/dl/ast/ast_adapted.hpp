// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DL_AST_AST_ADAPTED_HPP_
#define RUNIR_KR_POLICY_DL_AST_AST_ADAPTED_HPP_

#include "runir/kr/parser/ast_adapted.hpp"
#include "runir/kr/policy/dl/ast/ast.hpp"

#include <boost/fusion/include/adapt_struct.hpp>

BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::Condition, observation, feature)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::Effect, observation, feature)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::policy::dl::ast::Argument) (Category), symbol)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::policy::dl::ast::Register) (Category), symbol)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::policy::dl::ast::Feature) (Category), symbol, expression)

BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::QueryFeature, symbol, expression)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::policy::dl::ast::HeadFeature) (Category), symbol, head)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::SymbolExpression, symbol)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::NamedValue, value)

BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::policy::dl::ast::LoadRule) (Category), conditions, feature, slot, effects)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::policy::dl::ast::ChooseRule) (Category), conditions, feature, slot, effects, order)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::OrderTerm, direction, feature)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::PolicyRule, conditions, effects)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::ControlRule, conditions)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::DoRule, conditions, action, arguments, effects)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::ActionRule, conditions, action, query_feature, effects)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::CallRule, conditions, callee, arguments)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::BacktrackRule, conditions)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::ArgumentObject, name)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::RegisterObject, name)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::XCondition, belongs, object, feature)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::XEffect, enter, object, feature)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::Crule, action, arguments, conditions, xconditions, xeffects, effects)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::ResetPair, before, after)

BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::DatalogAtom, relation, terms)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::DatalogGoalAtom, predicate, terms, negative)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::DatalogNegation, atom)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::DatalogNegatedGoal, atom)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::DatalogComparison, op, lhs, rhs)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::DatalogArithmetic, result, op, lhs, rhs)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::DatalogAggregate, function, result, value, body)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::DatalogHead, relation, terms, min)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::DatalogRule, head, body)

BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::RuleEntry, symbol, source, target, rules)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::Module, name, arguments, registers, entry, memory_states, datalog, features, rule_entries, reset_pairs)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::dl::ast::Program, entry, modules)

#endif
