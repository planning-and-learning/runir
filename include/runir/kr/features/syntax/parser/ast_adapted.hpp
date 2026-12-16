// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_PARSER_AST_ADAPTED_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_PARSER_AST_ADAPTED_HPP_

#include "runir/kr/features/syntax/ast/ast_fwd.hpp"

#include <boost/fusion/include/adapt_struct.hpp>

BOOST_FUSION_ADAPT_STRUCT(runir::kr::features::ast::FeatureName, name)

#endif
