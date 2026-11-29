// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_EXT_DL_AST_AST_ADAPTED_HPP_
#define RUNIR_KR_PS_EXT_DL_AST_AST_ADAPTED_HPP_

#include "runir/kr/parser/ast_adapted.hpp"
#include "runir/kr/ps/ext/dl/ast/ast.hpp"

#include <boost/fusion/include/adapt_struct.hpp>

BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::ps::ext::dl::ast::Argument) (Category), symbol)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::ps::ext::dl::ast::Register) (Category), symbol)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::ps::ext::dl::ast::Feature) (Category), symbol, expression)

BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::QueryFeature, symbol, expression)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::ps::ext::dl::ast::HeadFeature) (Category), symbol, head)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::SymbolExpression, symbol)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::NamedValue, value)

BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::ps::ext::dl::ast::LoadRule) (Category), conditions, feature, slot, effects)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::ps::ext::dl::ast::ChooseRule) (Category), conditions, feature, slot, effects, order)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::OrderTerm, direction, feature)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::SketchRule, conditions, effects)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::DoRule, conditions, action, arguments, effects)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::ActionRule, conditions, action, query_feature, effects)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::CallRule, conditions, callee, arguments)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::BacktrackRule, conditions)

BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::DatalogAtom, relation, terms)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::DatalogGoalAtom, predicate, terms, negative)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::DatalogNegation, atom)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::DatalogNegatedGoal, atom)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::DatalogComparison, op, lhs, rhs)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::DatalogArithmetic, result, op, lhs, rhs)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::DatalogAggregate, function, result, value, body)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::DatalogHead, relation, terms, min)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::DatalogRule, head, body)

BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::RuleEntry, symbol, source, target, rules)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::Module, name, arguments, registers, entry, memory_states, datalog, features, rule_entries)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::ps::ext::dl::ast::Program, entry, modules)

#endif
