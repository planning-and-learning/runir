// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_SYNTAX_PARSER_AST_ADAPTED_HPP_
#define RUNIR_KR_ARITHMETIC_SYNTAX_PARSER_AST_ADAPTED_HPP_

#include "runir/kr/arithmetic/syntax/ast/ast.hpp"

#include <boost/fusion/include/adapt_struct.hpp>

BOOST_FUSION_ADAPT_STRUCT(runir::kr::arithmetic::ast::Constant, value)
BOOST_FUSION_ADAPT_TPL_STRUCT((Tag), (runir::kr::arithmetic::ast::Binary) (Tag), left_operand, right_operand)

#endif
