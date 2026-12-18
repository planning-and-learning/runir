// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ATOMS_SYNTAX_PARSER_AST_ADAPTED_HPP_
#define RUNIR_KR_ATOMS_SYNTAX_PARSER_AST_ADAPTED_HPP_

#include "runir/kr/atoms/syntax/ast/ast.hpp"

#include <boost/fusion/include/adapt_struct.hpp>

BOOST_FUSION_ADAPT_STRUCT(runir::kr::atoms::ast::AtomicState, predicate_name)
BOOST_FUSION_ADAPT_STRUCT(runir::kr::atoms::ast::AtomicGoal, predicate_name, polarity)

#endif
