// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_ARITHMETIC_ADAPTORS_SYNTAX_AST_BUILDER_HPP_
#define RUNIR_SRC_KR_ARITHMETIC_ADAPTORS_SYNTAX_AST_BUILDER_HPP_

#include "kr/features/syntax/ast_context.hpp"

/// Builds a term into a numerical arithmetic feature and a comparison into a Boolean one. An operand of another
/// language (or a feature name) is an input bound to its numerical feature.
namespace runir::kr::arithmetic::adaptors
{
runir::kr::features::FeatureView<runir::kr::features::NumericalTag> build_feature(const ast::Term& node,
                                                                                                   const runir::kr::features::AstContext& context);
runir::kr::features::FeatureView<runir::kr::features::BooleanTag> build_feature(const ast::Comparison& node,
                                                                                                 const runir::kr::features::AstContext& context);
}

#endif
