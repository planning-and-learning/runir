// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/relational/outputs/syntax/ast_builder.hpp"

#include "kr/features/syntax/ast_builder.hpp"
#include "kr/features/syntax/resolution.hpp"
#include "runir/kr/features/syntax/arity.hpp"
#include "runir/kr/relational/outputs/syntax/feature_builder.hpp"

#include <boost/variant/apply_visitor.hpp>
#include <string>

namespace runir::kr::relational::outputs
{
namespace
{
using runir::kr::features::AstContext;

expression::Repository& queries(const AstContext& context) { return context.repository.get<expression::Repository>(); }

/// The query record of Tag, built by `fill`, wrapped in its query.
template<typename Tag, typename Fill>
expression::QueryView<> make(const AstContext& context, Fill&& fill)
{
    const auto record =
        runir::kr::features::intern_record<expression::Query<Tag>>(queries(context), context.builders.relational, std::forward<Fill>(fill));
    return runir::kr::features::intern_record<expression::Query<>>(
        queries(context),
        context.builders.relational,
        [&](auto& data) { urd::assign(data.variant, record); });
}

auto column(const expression::ast::Identifier& name, const AstContext& context)
{ return runir::kr::features::intern_record<expression::QueryColumn>(queries(context), context.builders.relational, [&](auto& data) { data.name = name.text; }); }

expression::QueryView<> build(const expression::ast::Query& node, const AstContext& context);

expression::QueryView<> build_node(const expression::ast::QueryAtomicState& node, const AstContext& context)
{
    return runir::kr::features::resolve_predicate(context.domain,
                                                node.predicate_name,
                                                node.columns.size(),
                                                "q_atomic_state",
                                                context.diagnostics,
                                                [&]<typename T>(T, auto predicate)
                                                {
                                                    return make<expression::AtomicStateTag<T>>(context,
                                                                                               [&](auto& data)
                                                                                               {
                                                                                                   urd::assign(data.predicate, predicate);
                                                                                                   data.columns = build_columns(node.columns, queries(context), context.builders.relational);
                                                                                               });
                                                });
}

expression::QueryView<> build_node(const expression::ast::QueryAtomicGoal& node, const AstContext& context)
{
    return runir::kr::features::resolve_predicate(context.domain,
                                                node.predicate_name,
                                                node.columns.size(),
                                                "q_atomic_goal",
                                                context.diagnostics,
                                                [&]<typename T>(T, auto predicate)
                                                {
                                                    return make<expression::AtomicGoalTag<T>>(context,
                                                                                              [&](auto& data)
                                                                                              {
                                                                                                  urd::assign(data.predicate, predicate);
                                                                                                  data.polarity = node.polarity;
                                                                                                  data.columns = build_columns(node.columns, queries(context), context.builders.relational);
                                                                                              });
                                                });
}

/// The input of a q_input bound to `feature`: a relation into as many columns as its arity, a Boolean into none, a
/// number into one.
template<runir::kr::features::FeatureTag Category>
expression::QueryView<> bind_input(const expression::ast::QueryInput& node, runir::kr::features::FeatureView<Category> feature, const AstContext& context)
{
    std::size_t arity = 0;
    if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
        arity = runir::kr::features::arity(feature);
    else if constexpr (std::same_as<Category, runir::kr::features::NumericalTag>)
        arity = 1;
    if (arity != node.columns.size())
        context.diagnostics.throw_at(node,
                                     runir::kr::InvalidExpressionError(std::string("q_input reads a ") + Category::keyword + " feature of arity "
                                                                       + std::to_string(arity) + " into " + std::to_string(node.columns.size()) + " columns."));
    const auto input = runir::kr::features::intern_record<inputs::Input<Category>>(
        queries(context),
        context.builders.relational,
        [&](auto& data) { data.feature = runir::kr::features::InputIdentifier<Category>(feature.index().value); });
    return make<expression::InputTag<Category>>(context,
                                                [&](auto& data)
                                                {
                                                    data.input = input.index();
                                                    data.columns = build_columns(node.columns, queries(context), context.builders.relational);
                                                });
}

/// q_input: an input of the query bound to the feature of its operand; a feature name of any category.
expression::QueryView<> build_node(const expression::ast::QueryInput& node, const AstContext& context)
{
    return boost::apply_visitor(
        [&]<typename Operand>(const Operand& operand) -> expression::QueryView<>
        {
            const auto& expression = operand.get();
            if constexpr (std::same_as<Operand, runir::kr::features::ast::RelationOperand>)
            {
                if (const auto* name = boost::get<runir::kr::features::ast::FeatureName>(&expression.get()))
                {
                    const auto it = context.names.features.find(name->name.text);
                    if (it == context.names.features.end())
                        context.diagnostics.throw_at(name->name, runir::kr::UndefinedSymbolError("feature", name->name.text));
                    return std::visit([&]<runir::kr::features::FeatureTag Category>(urd::index<runir::kr::features::Feature<Category>> index)
                                      { return bind_input<Category>(node, context.repository.view(index), context); },
                                      it->second);
                }
            }
            return bind_input(node, runir::kr::features::build_feature(expression, context), context);
        },
        node.operand.get());
}

template<typename Tag>
expression::QueryView<> build_node(const expression::ast::QueryBinary<Tag>& node, const AstContext& context)
{
    const auto left = build(node.left_operand.get(), context);
    const auto right = build(node.right_operand.get(), context);
    return make<Tag>(context,
                     [&](auto& data)
                     {
                         urd::assign(data.left_operand, left);
                         urd::assign(data.right_operand, right);
                     });
}

template<typename Tag>
expression::QueryView<> build_node(const expression::ast::QueryColumns<Tag>& node, const AstContext& context)
{
    const auto operand = build(node.operand.get(), context);
    return make<Tag>(context,
                     [&](auto& data)
                     {
                         urd::assign(data.operand, operand);
                         data.columns = build_columns(node.columns, queries(context), context.builders.relational);
                     });
}

expression::QueryView<> build_node(const expression::ast::QueryGenericJoin& node, const AstContext& context)
{
    auto args = urd::Store<urd::sequence<expression::QueryView<>>> {};
    for (const auto& arg : node.args)
        args.push_back(build(arg.get(), context));
    return make<expression::QueryGenericJoinTag>(context,
                                                 [&](auto& data)
                                                 {
                                                     for (const auto arg : args)
                                                         urd::append(data.args, arg);
                                                     data.variable_order = build_columns(node.variable_order, queries(context), context.builders.relational);
                                                     data.output_order = build_columns(node.output_order, queries(context), context.builders.relational);
                                                 });
}

expression::QueryView<> build_node(const expression::ast::QueryEmpty& node, const AstContext& context)
{ return make<expression::QueryEmptyTag>(context, [&](auto& data) { data.columns = build_columns(node.columns, queries(context), context.builders.relational); }); }

expression::QueryView<> build_node(const expression::ast::QuerySelectEqual& node, const AstContext& context)
{
    const auto operand = build(node.operand.get(), context);
    const auto left = column(node.left_column, context);
    const auto right = column(node.right_column, context);
    return make<expression::QuerySelectEqualTag>(context,
                                                 [&](auto& data)
                                                 {
                                                     urd::assign(data.operand, operand);
                                                     urd::assign(data.left_column, left);
                                                     urd::assign(data.right_column, right);
                                                 });
}

expression::QueryView<> build_node(const expression::ast::QuerySelectValue& node, const AstContext& context)
{
    const auto operand = build(node.operand.get(), context);
    const auto object = runir::kr::features::require_object(context.domain, node.object_name, context.diagnostics);
    const auto selected = column(node.column, context);
    return make<expression::QuerySelectValueTag>(context,
                                                 [&](auto& data)
                                                 {
                                                     urd::assign(data.operand, operand);
                                                     urd::assign(data.column, selected);
                                                     urd::assign(data.object, object);
                                                 });
}

/// A query; an error a record's construction reports (a schema mismatch) is located at the node.
expression::QueryView<> build(const expression::ast::Query& node, const AstContext& context)
{
    return boost::apply_visitor(
        [&](const auto& alternative) -> expression::QueryView<>
        {
            try
            {
                return build_node(alternative, context);
            }
            catch (const runir::kr::InvalidExpressionError& error)
            {
                if (error.diagnostic().location)
                    throw;
                context.diagnostics.throw_at(alternative, runir::kr::InvalidExpressionError(error.message()));
            }
            catch (const std::logic_error& error)
            {
                context.diagnostics.throw_at(alternative, runir::kr::InvalidExpressionError(error.what()));
            }
        },
        node.get());
}

}  // namespace

Columns build_columns(const urd::Store<urd::sequence<runir::kr::features::ast::Identifier>>& names, expression::Repository& repository, expression::Builder& builder)
{
    auto result = Columns {};
    for (const auto& name : names)
        urd::append(result, runir::kr::features::intern_record<expression::QueryColumn>(repository, builder, [&](auto& data) { data.name = name.text; }));
    return result;
}

FeatureView intern_feature(expression::QueryView<> query, std::string_view symbol, runir::kr::features::Repository& repository, runir::kr::features::Builder& builder)
{
    auto data = runir::kr::features::checkout<ConcreteFeature<runir::kr::features::RelationTag>>(builder);
    urd::assign(data->query, query);
    return runir::kr::features::intern_concrete_feature<runir::kr::features::RelationTag>(repository.insert(*data, builder).first, symbol, repository, builder);
}

FeatureView build_feature(const expression::ast::Query& node, const AstContext& context) { return intern_feature(build(node, context), "", context.repository, context.builders.features); }

}  // namespace runir::kr::relational::outputs
