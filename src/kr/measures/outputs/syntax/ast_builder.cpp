// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/measures/outputs/syntax/ast_builder.hpp"

#include "kr/features/syntax/ast_builder.hpp"
#include "runir/kr/errors.hpp"
#include "runir/kr/features/syntax/arity.hpp"
#include "runir/kr/measures/outputs/syntax/feature_builder.hpp"
#include "runir/kr/measures/syntax/repository.hpp"

#include <charconv>
#include <memory>
#include <string>
#include <string_view>
#include <system_error>

namespace runir::kr::measures::outputs
{
namespace
{
/// The position of n_min's column x1 … xk in its operand of arity k.
ygg::uint_t
column(const ast::Min& node, runir::kr::features::FeatureView<runir::kr::features::RelationTag> operand, const runir::kr::features::AstContext& context)
{
    const auto& name = node.column.text;
    const auto arity = runir::kr::features::arity(operand);
    auto position = std::size_t { 0 };
    const auto digits = name.size() > 1 && name.front() == 'x' ? std::string_view(name).substr(1) : std::string_view {};
    const auto [end, error] = std::from_chars(std::to_address(digits.begin()), std::to_address(digits.end()), position);
    if (digits.empty() || error != std::errc {} || end != std::to_address(digits.end()) || position == 0 || position > arity)
        context.diagnostics.throw_at(
            node.column,
            runir::kr::InvalidExpressionError("n_min reads a column x1 … x" + std::to_string(arity) + " of its relation, not " + name + "."));
    return ygg::to_uint_t(position - 1);
}

template<OutputCategory Category, MeasureTag Tag>
runir::kr::features::FeatureView<Category> build(const ast::Measure<Tag>& node, const runir::kr::features::AstContext& context)
{
    auto& repository = context.repository;
    const auto operand = runir::kr::features::build_feature(node.operand.get(), context);
    const auto input = runir::kr::features::intern_record<inputs::Input>(
        repository.get<Repository>(),
        context.builders.measures,
        [&](auto& data) { data.feature = runir::kr::features::InputIdentifier<runir::kr::features::RelationTag>(operand.index().value); });
    const auto measure = runir::kr::features::intern_record<Measure<Tag>>(repository.get<Repository>(),
                                                                          context.builders.measures,
                                                                          [&](auto& data)
                                                                          {
                                                                              data.operand = input.index();
                                                                              if constexpr (std::same_as<Tag, MinTag>)
                                                                                  data.column = column(node, operand, context);
                                                                          });
    auto data = runir::kr::features::checkout<ConcreteFeature<Category>>(context.builders.measures);
    urd::assign(data->expression, measure);
    const auto concrete = repository.get<Repository>().insert(*data, context.builders.measures).first;
    return runir::kr::features::intern_concrete_feature<Category>(concrete, "", repository, context.builders.features);
}
}  // namespace

runir::kr::features::FeatureView<runir::kr::features::BooleanTag> build_feature(const ast::Nonempty& node, const runir::kr::features::AstContext& context)
{ return build<runir::kr::features::BooleanTag>(node, context); }

runir::kr::features::FeatureView<runir::kr::features::NumericalTag> build_feature(const ast::Count& node, const runir::kr::features::AstContext& context)
{ return build<runir::kr::features::NumericalTag>(node, context); }

runir::kr::features::FeatureView<runir::kr::features::NumericalTag> build_feature(const ast::Min& node, const runir::kr::features::AstContext& context)
{ return build<runir::kr::features::NumericalTag>(node, context); }

}  // namespace runir::kr::measures::outputs
