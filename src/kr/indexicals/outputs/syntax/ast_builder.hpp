// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_INDEXICALS_OUTPUTS_SYNTAX_AST_BUILDER_HPP_
#define RUNIR_SRC_KR_INDEXICALS_OUTPUTS_SYNTAX_AST_BUILDER_HPP_

#include "kr/features/syntax/ast_context.hpp"

#include <string_view>

/// A register or an argument in an expression: the indexical feature its declaration has (features::Names).
namespace runir::kr::indexicals::outputs
{
runir::kr::features::FeatureView<runir::kr::features::RelationTag> build_feature(const ast::Register& node, const runir::kr::features::AstContext& context);

template<runir::kr::features::FeatureTag Category>
runir::kr::features::FeatureView<Category> build_feature(const ast::Argument<Category>& node, const runir::kr::features::AstContext& context);

/// The indexical feature of a declared register or argument, for its declaration (features::Declaration).
template<runir::kr::features::FeatureTag FeatureTag, typename Reference>
runir::kr::features::FeatureView<FeatureTag> intern_feature(urd::index<Reference> reference, runir::kr::features::Repository& repository, runir::kr::features::LanguageBuilders& builders);

}  // namespace runir::kr::indexicals::outputs

#endif
