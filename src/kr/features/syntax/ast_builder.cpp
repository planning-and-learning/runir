// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/features/syntax/ast_builder.hpp"

#include "kr/arithmetic/outputs/syntax/ast_builder.hpp"
#include "kr/atoms/outputs/syntax/ast_builder.hpp"
#include "kr/description_logic/outputs/syntax/ast_builder.hpp"
#include "kr/indexicals/outputs/syntax/ast_builder.hpp"
#include "kr/measures/outputs/syntax/ast_builder.hpp"
#include "kr/propositional/outputs/syntax/ast_builder.hpp"
#include "kr/relational/outputs/syntax/ast_builder.hpp"

#include <boost/variant/apply_visitor.hpp>

namespace runir::kr::features
{
namespace dl = runir::kr::description_logic;

template<FeatureTag Category>
FeatureView<Category> resolve_feature(const ast::FeatureName& node, const AstContext& context)
{
    const auto it = context.names.features.find(node.name.text);
    if (it == context.names.features.end())
        context.diagnostics.throw_at(node.name, runir::kr::UndefinedSymbolError("feature", node.name.text));
    const auto* feature = std::get_if<urd::index<Feature<Category>>>(&it->second);
    if (!feature)
        context.diagnostics.throw_at(node.name,
                                     runir::kr::InvalidExpressionError("Feature `" + node.name.text + "` is not a " + Category::keyword + " feature."));
    return context.repository.view(*feature);
}

template FeatureView<RelationTag> resolve_feature(const ast::FeatureName&, const AstContext&);
template FeatureView<runir::kr::features::BooleanTag> resolve_feature(const ast::FeatureName&, const AstContext&);
template FeatureView<runir::kr::features::NumericalTag> resolve_feature(const ast::FeatureName&, const AstContext&);

FeatureView<RelationTag> build_feature(const ast::RelationExpression& node, const AstContext& context)
{
    return boost::apply_visitor(
        [&]<typename Node>(const Node& alternative) -> FeatureView<RelationTag>
        {
            if constexpr (std::same_as<Node, ast::FeatureName>)
                return resolve_feature<RelationTag>(alternative, context);
            else if constexpr (std::same_as<Node, runir::kr::atoms::ast::Atoms>)
                return runir::kr::atoms::outputs::build_feature(alternative, context);
            else if constexpr (std::same_as<Node, dl::ast::ConceptConstructor> || std::same_as<Node, dl::ast::RoleConstructor>)
                return dl::outputs::intern_feature(dl::outputs::build_constructor(alternative, context), "", context.repository, context.builders.features);
            else if constexpr (requires { runir::kr::relational::outputs::build_feature(alternative, context); })
                return runir::kr::relational::outputs::build_feature(alternative, context);
            else
                return runir::kr::indexicals::outputs::build_feature(alternative, context);
        },
        node.get());
}

FeatureView<runir::kr::features::BooleanTag> build_feature(const ast::BooleanExpression& node, const AstContext& context)
{
    return boost::apply_visitor(
        [&]<typename Node>(const Node& alternative) -> FeatureView<runir::kr::features::BooleanTag>
        {
            if constexpr (std::same_as<Node, ast::FeatureName>)
                return resolve_feature<runir::kr::features::BooleanTag>(alternative, context);
            else if constexpr (std::same_as<Node, runir::kr::propositional::ast::Proposition>)
                return runir::kr::propositional::outputs::build_feature(alternative, context);
            else if constexpr (std::same_as<Node, runir::kr::arithmetic::ast::Comparison>)
                return runir::kr::arithmetic::outputs::build_feature(alternative, context);
            else if constexpr (std::same_as<Node, runir::kr::measures::ast::Nonempty>)
                return runir::kr::measures::outputs::build_feature(alternative, context);
            else
                return runir::kr::indexicals::outputs::build_feature(alternative, context);
        },
        node.get());
}

FeatureView<runir::kr::features::NumericalTag> build_feature(const ast::NumericalExpression& node, const AstContext& context)
{
    return boost::apply_visitor(
        [&]<typename Node>(const Node& alternative) -> FeatureView<runir::kr::features::NumericalTag>
        {
            if constexpr (std::same_as<Node, ast::FeatureName>)
                return resolve_feature<runir::kr::features::NumericalTag>(alternative, context);
            else if constexpr (std::same_as<Node, runir::kr::arithmetic::ast::Term>)
                return runir::kr::arithmetic::outputs::build_feature(alternative, context);
            else if constexpr (std::same_as<Node, runir::kr::measures::ast::Count> || std::same_as<Node, runir::kr::measures::ast::Min>)
                return runir::kr::measures::outputs::build_feature(alternative, context);
            else
                return runir::kr::indexicals::outputs::build_feature(alternative, context);
        },
        node.get());
}

}  // namespace runir::kr::features
