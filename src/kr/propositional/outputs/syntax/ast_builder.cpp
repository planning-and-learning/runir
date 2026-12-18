// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/propositional/outputs/syntax/ast_builder.hpp"

#include "kr/features/syntax/ast_builder.hpp"
#include "kr/features/syntax/resolution.hpp"
#include "runir/kr/propositional/outputs/syntax/feature_builder.hpp"
#include "runir/kr/propositional/syntax/repository.hpp"

#include <boost/mp11/algorithm.hpp>
#include <boost/variant/apply_visitor.hpp>

namespace runir::kr::propositional::outputs
{
namespace
{
namespace dl = runir::kr::description_logic;
using runir::kr::features::AstContext;

/// A proposition's record, viewed in the propositional repository.
using Expression = boost::mp11::mp_rename<boost::mp11::mp_transform_q<boost::mp11::mp_bind_back<urd::index_view, Repository>, ExpressionTypes>, std::variant>;

template<typename Record, typename Fill>
Expression intern(const AstContext& context, Fill&& fill)
{ return runir::kr::features::intern_record<Record>(context.repository.get<Repository>(), context.builders.propositional, std::forward<Fill>(fill)); }

Expression build(const ast::Proposition& node, const AstContext& context);

/// An operand: a proposition as it is, any other Boolean expression an input bound to its feature.
Expression build_operand(const ast::Operand& operand, const AstContext& context)
{
    const auto& expression = operand.get();
    if (const auto* proposition = boost::get<ast::Proposition>(&expression.get()))
        return build(*proposition, context);
    const auto feature = runir::kr::features::build_feature(expression, context);
    return intern<inputs::Input>(context, [&](auto& data) { data.feature = runir::kr::features::InputIdentifier<runir::kr::features::BooleanTag>(feature.index().value); });
}

template<typename SyntaxTag>
Expression build_node(const ast::Atom<SyntaxTag>& node, const AstContext& context)
{
    constexpr auto is_state = std::same_as<SyntaxTag, AtomicStateSyntaxTag>;
    return runir::kr::features::resolve_predicate(context.domain,
                                                node.predicate_name,
                                                0,
                                                SyntaxTag::keyword,
                                                context.diagnostics,
                                                [&]<typename T>(T, auto predicate) -> Expression
                                                {
                                                    using AtomicTag = std::conditional_t<is_state, AtomicStateTag<T>, AtomicGoalTag<T>>;
                                                    return intern<Atom<AtomicTag>>(context,
                                                                                   [&](auto& data)
                                                                                   {
                                                                                       urd::assign(data.predicate, predicate);
                                                                                       if constexpr (!is_state)
                                                                                           data.polarity = node.polarity;
                                                                                   });
                                                });
}

Expression build_node(const ast::Constant& node, const AstContext& context)
{ return intern<Constant>(context, [&](auto& data) { data.value = node.value; }); }

Expression build_node(const ast::Not& node, const AstContext& context)
{
    const auto operand = build_operand(node.operand, context);
    return intern<Not>(context, [&](auto& data) { std::visit([&](auto view) { urd::assign(data.operand, view); }, operand); });
}

/// b_and, b_or (a connective) and b_eq, b_neq (a comparison of truth values).
template<typename Tag>
Expression build_node(const ast::Binary<Tag>& node, const AstContext& context)
{
    using Kind = std::conditional_t<std::same_as<Tag, AndTag> || std::same_as<Tag, OrTag>, LogicalOperatorKind, ComparisonOperatorKind>;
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

Expression build(const ast::Proposition& node, const AstContext& context)
{ return boost::apply_visitor([&](const auto& alternative) { return build_node(alternative, context); }, node.get()); }

}  // namespace

runir::kr::features::FeatureView<runir::kr::features::BooleanTag> build_feature(const ast::Proposition& node, const AstContext& context)
{
    const auto expression = build(node, context);
    auto& builder = context.builders.features;
    auto data = runir::kr::features::checkout<ConcreteFeature<runir::kr::features::BooleanTag>>(builder);
    std::visit([&](auto view) { urd::assign(data->expression, view); }, expression);
    return runir::kr::features::intern_concrete_feature<runir::kr::features::BooleanTag>(context.repository.insert(*data, builder).first, "", context.repository, builder);
}

}  // namespace runir::kr::propositional::outputs
