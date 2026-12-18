// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/arithmetic/outputs/syntax/ast_builder.hpp"

#include "kr/features/syntax/ast_builder.hpp"
#include "runir/kr/arithmetic/outputs/syntax/feature_builder.hpp"
#include "runir/kr/arithmetic/syntax/repository.hpp"

#include <boost/mp11/algorithm.hpp>
#include <boost/variant/apply_visitor.hpp>

namespace runir::kr::arithmetic::outputs
{
namespace
{
namespace dl = runir::kr::description_logic;
using runir::kr::features::AstContext;

/// A term's record, viewed in the arithmetic repository.
using Term = boost::mp11::mp_rename<boost::mp11::mp_transform_q<boost::mp11::mp_bind_back<urd::index_view, Repository>, NumericalExpressionTypes>, std::variant>;

template<typename Record, typename Fill>
urd::index_view<Record, Repository> intern(const AstContext& context, Fill&& fill)
{ return runir::kr::features::intern_record<Record>(context.repository.get<Repository>(), context.builders.arithmetic, std::forward<Fill>(fill)); }

Term build(const ast::Term& node, const AstContext& context);

/// An operand: a term as it is, any other numerical expression an input bound to its feature.
Term build_operand(const ast::Operand& operand, const AstContext& context)
{
    const auto& expression = operand.get();
    if (const auto* term = boost::get<ast::Term>(&expression.get()))
        return build(*term, context);
    const auto feature = runir::kr::features::build_feature(expression, context);
    return intern<inputs::Input>(context, [&](auto& data) { data.feature = runir::kr::features::InputIdentifier<runir::kr::features::NumericalTag>(feature.index().value); });
}

/// n_add .. n_max (Kind: ArithmeticOperatorKind) and b_eq .. b_ge (ComparisonOperatorKind).
template<typename Kind, typename Tag>
urd::index_view<BinaryOperator<Kind>, Repository> build_binary(const ast::Binary<Tag>& node, const AstContext& context)
{
    const auto left = build_operand(node.left_operand, context);
    const auto right = build_operand(node.right_operand, context);
    return intern<BinaryOperator<Kind>>(context,
                                        [&](auto& data)
                                        {
                                            data.operation = Tag::operation;
                                            std::visit([&](auto view) { urd::assign(data.left_operand, view); }, left);
                                            std::visit([&](auto view) { urd::assign(data.right_operand, view); }, right);
                                        });
}

Term build_node(const ast::Constant& node, const AstContext& context)
{ return intern<Constant>(context, [&](auto& data) { data.value = node.value; }); }

template<typename Tag>
Term build_node(const ast::Binary<Tag>& node, const AstContext& context)
{ return build_binary<ArithmeticOperatorKind>(node, context); }

Term build(const ast::Term& node, const AstContext& context)
{ return boost::apply_visitor([&](const auto& alternative) { return build_node(alternative, context); }, node.get()); }

/// The anonymous arithmetic feature of Category over `expression` (a record's view).
template<typename Category, typename Expression>
runir::kr::features::FeatureView<Category> intern_feature(const Expression& expression, const AstContext& context)
{
    auto data = runir::kr::features::checkout<ConcreteFeature<Category>>(context.builders.arithmetic);
    urd::assign(data->expression, expression);
    const auto concrete = context.repository.get<Repository>().insert(*data, context.builders.arithmetic).first;
    return runir::kr::features::intern_concrete_feature<Category>(concrete, "", context.repository, context.builders.features);
}

}  // namespace

runir::kr::features::FeatureView<runir::kr::features::NumericalTag> build_feature(const ast::Term& node, const AstContext& context)
{ return std::visit([&](auto view) { return intern_feature<runir::kr::features::NumericalTag>(view, context); }, build(node, context)); }

runir::kr::features::FeatureView<runir::kr::features::BooleanTag> build_feature(const ast::Comparison& node, const AstContext& context)
{
    return boost::apply_visitor([&](const auto& alternative)
                                { return intern_feature<runir::kr::features::BooleanTag>(build_binary<runir::kr::arithmetic::ComparisonOperatorKind>(alternative, context), context); },
                                node.get());
}

}  // namespace runir::kr::arithmetic::outputs
