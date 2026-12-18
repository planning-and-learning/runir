// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_SYNTAX_PARSER_AST_ADAPTED_HPP_
#define RUNIR_KR_INDEXICALS_SYNTAX_PARSER_AST_ADAPTED_HPP_

#include "runir/kr/indexicals/syntax/ast/ast.hpp"

#include <boost/fusion/include/adapt_struct.hpp>

BOOST_FUSION_ADAPT_STRUCT(runir::kr::indexicals::ast::Register, reference)
BOOST_FUSION_ADAPT_TPL_STRUCT((Category), (runir::kr::indexicals::ast::Argument) (Category), reference)

#endif
