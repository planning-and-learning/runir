// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_SYNTAX_PARSER_AST_ADAPTED_HPP_
#define RUNIR_KR_MEASURES_SYNTAX_PARSER_AST_ADAPTED_HPP_

#include "runir/kr/measures/syntax/ast/ast.hpp"

#include <boost/fusion/include/adapt_struct.hpp>

BOOST_FUSION_ADAPT_TPL_STRUCT((Tag), (runir::kr::measures::ast::Measure) (Tag), operand)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::measures::ast::Min, column, operand)

#endif
