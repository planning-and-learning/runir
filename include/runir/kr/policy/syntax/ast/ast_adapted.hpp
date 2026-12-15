// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_AST_AST_ADAPTED_HPP_
#define RUNIR_KR_POLICY_SYNTAX_AST_AST_ADAPTED_HPP_

#include "runir/kr/policy/syntax/ast/ast.hpp"

#include <boost/fusion/include/adapt_struct.hpp>

BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::Condition, observation, feature)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::Effect, observation, feature)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::policy::ast::Argument) (Category), symbol)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::policy::ast::Register) (Category), symbol)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::policy::ast::Feature) (Category), symbol, expression)

BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::QueryFeature, symbol, expression)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::policy::ast::HeadFeature) (Category), symbol, head)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::SymbolExpression, symbol)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::NamedValue, value)

BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::policy::ast::LoadRule) (Category), conditions, feature, slot, effects)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::policy::ast::ChooseRule) (Category), conditions, feature, slot, effects, order)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::OrderTerm, direction, feature)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::PolicyRule, conditions, effects)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::ControlRule, conditions)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::DoRule, conditions, action, arguments, effects)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::ActionRule, conditions, action, query_feature, effects)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::CallRule, conditions, callee, arguments, effects)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::BacktrackRule, conditions)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::ArgumentObject, name)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::RegisterObject, name)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::XCondition, belongs, object, feature)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::XEffect, enter, object, feature)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::Crule, action, arguments, conditions, xconditions, xeffects, effects)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::ResetPair, before, after)

BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::DatalogAtom, relation, terms)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::DatalogGoalAtom, predicate, terms, negative)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::DatalogNegation, atom)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::DatalogNegatedGoal, atom)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::DatalogComparison, op, lhs, rhs)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::DatalogArithmetic, result, op, lhs, rhs)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::DatalogAggregate, function, result, value, body)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::DatalogHead, relation, terms, min)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::DatalogRule, head, body)

BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::RuleEntry, symbol, source, target, rules)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::Module, name, arguments, registers, entry, memory_states, datalog, features, rule_entries, reset_pairs)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::policy::ast::Program, entry, modules)

#endif
