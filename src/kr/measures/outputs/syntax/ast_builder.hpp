// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_MEASURES_OUTPUTS_SYNTAX_AST_BUILDER_HPP_
#define RUNIR_SRC_KR_MEASURES_OUTPUTS_SYNTAX_AST_BUILDER_HPP_

#include "kr/features/syntax/ast_context.hpp"

/// Builds b_nonempty, n_count and n_min into measure features over the feature of their relation expression.
namespace runir::kr::measures::outputs
{
runir::kr::features::FeatureView<runir::kr::features::BooleanTag> build_feature(const ast::Nonempty& node, const runir::kr::features::AstContext& context);
runir::kr::features::FeatureView<runir::kr::features::NumericalTag> build_feature(const ast::Count& node, const runir::kr::features::AstContext& context);
runir::kr::features::FeatureView<runir::kr::features::NumericalTag> build_feature(const ast::Min& node, const runir::kr::features::AstContext& context);
}

#endif
