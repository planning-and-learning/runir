// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_MEASURES_ADAPTORS_SYNTAX_AST_BUILDER_HPP_
#define RUNIR_SRC_KR_MEASURES_ADAPTORS_SYNTAX_AST_BUILDER_HPP_

#include "kr/features/syntax/ast_context.hpp"

/// Builds b_nonempty and n_count into measure features over the feature of their relation expression.
namespace runir::kr::measures::adaptors
{
runir::kr::features::FeatureView<runir::kr::features::BooleanTag> build_feature(const ast::Nonempty& node, const runir::kr::features::AstContext& context);
runir::kr::features::FeatureView<runir::kr::features::NumericalTag> build_feature(const ast::Count& node, const runir::kr::features::AstContext& context);
}

#endif
