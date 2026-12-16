// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_PROPOSITIONAL_ADAPTORS_SYNTAX_AST_BUILDER_HPP_
#define RUNIR_SRC_KR_PROPOSITIONAL_ADAPTORS_SYNTAX_AST_BUILDER_HPP_

#include "kr/features/syntax/ast_context.hpp"

/// Builds a proposition into a propositional feature. An operand of another language (or a feature name) is an input
/// bound to its Boolean feature.
namespace runir::kr::propositional::adaptors
{
runir::kr::features::FeatureView<runir::kr::features::BooleanTag> build_feature(const ast::Proposition& node,
                                                                                                 const runir::kr::features::AstContext& context);
}

#endif
