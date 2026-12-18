// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_PARSER_AST_ADAPTED_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_PARSER_AST_ADAPTED_HPP_

#include "runir/kr/propositional/syntax/ast/ast.hpp"

#include <boost/fusion/include/adapt_struct.hpp>

BOOST_FUSION_ADAPT_STRUCT(runir::kr::propositional::ast::AtomicState, predicate_name)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::propositional::ast::AtomicGoal, predicate_name, polarity)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::propositional::ast::Constant, value)
BOOST_FUSION_ADAPT_TPL_STRUCT((Tag), (runir::kr::propositional::ast::Binary)(Tag), left_operand, right_operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::propositional::ast::Not, operand)

#endif
