// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/measures/outputs/syntax/ast_builder.hpp"

#include "kr/features/syntax/ast_builder.hpp"
#include "runir/kr/measures/outputs/syntax/feature_builder.hpp"
#include "runir/kr/measures/syntax/repository.hpp"

namespace runir::kr::measures::outputs
{
namespace
{
template<OutputCategory Category>
runir::kr::features::FeatureView<Category> build(const ast::Measure<MeasureTagOf<Category>>& node, const runir::kr::features::AstContext& context)
{
    auto& repository = context.repository;
    const auto operand = runir::kr::features::build_feature(node.operand.get(), context);
    const auto input = runir::kr::features::intern_record<inputs::Input>(
        repository.get<Repository>(),
        context.builders.measures,
        [&](auto& data) { data.feature = runir::kr::features::InputIdentifier<runir::kr::features::RelationTag>(operand.index().value); });
    const auto measure = runir::kr::features::intern_record<Measure<MeasureTagOf<Category>>>(repository.get<Repository>(),
                                                                                             context.builders.measures,
                                                                                             [&](auto& data) { data.operand = input.index(); });
    auto& builder = context.builders.features;
    auto data = runir::kr::features::checkout<ConcreteFeature<Category>>(builder);
    urd::assign(data->expression, measure);
    return runir::kr::features::intern_concrete_feature<Category>(repository.insert(*data, builder).first, "", repository, builder);
}
}  // namespace

runir::kr::features::FeatureView<runir::kr::features::BooleanTag> build_feature(const ast::Nonempty& node, const runir::kr::features::AstContext& context)
{ return build<runir::kr::features::BooleanTag>(node, context); }

runir::kr::features::FeatureView<runir::kr::features::NumericalTag> build_feature(const ast::Count& node, const runir::kr::features::AstContext& context)
{ return build<runir::kr::features::NumericalTag>(node, context); }

}  // namespace runir::kr::measures::outputs
