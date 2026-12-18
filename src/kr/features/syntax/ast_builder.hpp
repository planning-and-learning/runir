// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_FEATURES_SYNTAX_AST_BUILDER_HPP_
#define RUNIR_SRC_KR_FEATURES_SYNTAX_AST_BUILDER_HPP_

#include "kr/features/syntax/ast_context.hpp"

#include <string_view>

/// Builds one expression into its feature: a feature name as the feature it names, an expression of a language through
/// that language's builder (<language>/outputs/syntax/ast_builder.hpp), whose operands of other languages come back
/// here.
namespace runir::kr::features
{
FeatureView<RelationTag> build_feature(const ast::RelationExpression& node, const AstContext& context);
FeatureView<runir::kr::features::BooleanTag> build_feature(const ast::BooleanExpression& node, const AstContext& context);
FeatureView<runir::kr::features::NumericalTag> build_feature(const ast::NumericalExpression& node, const AstContext& context);

/// The feature of Category a name refers to.
template<FeatureTag Category>
FeatureView<Category> resolve_feature(const ast::FeatureName& node, const AstContext& context);

/// The feature of a concrete feature of Category (a record of its language's repository), named `symbol` (empty:
/// anonymous).
template<FeatureTag Category, typename Concrete, typename C>
FeatureView<Category> intern_concrete_feature(urd::index_view<Concrete, C> concrete, std::string_view symbol, Repository& repository, Builder& builder)
{
    auto feature_data = checkout<Feature<Category>>(builder);
    feature_data->symbol = symbol;
    urd::assign(feature_data->variant, concrete);
    return repository.insert(*feature_data, builder).first;
}

/// `feature` named `symbol`: itself where it has that name, else a feature of that name over its concrete feature.
template<FeatureTag Category>
FeatureView<Category> named_feature(FeatureView<Category> feature, std::string_view symbol, Repository& repository, Builder& builder)
{
    if (std::string_view(feature.symbol()) == symbol)
        return feature;
    return std::visit([&](auto concrete) { return intern_concrete_feature<Category>(concrete, symbol, repository, builder); }, feature.variant());
}

}  // namespace runir::kr::features

#endif
