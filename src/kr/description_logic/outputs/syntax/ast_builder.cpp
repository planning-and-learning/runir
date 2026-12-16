// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/description_logic/outputs/syntax/ast_builder.hpp"

#include "kr/features/syntax/ast_builder.hpp"
#include "kr/features/syntax/resolution.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_builder.hpp"
#include "runir/kr/features/syntax/arity.hpp"

#include <boost/variant/apply_visitor.hpp>
#include <optional>
#include <string>
#include <type_traits>
#include <urd/elements/flat_containers.hpp>

namespace runir::kr::description_logic::outputs
{
namespace
{
using runir::kr::features::AstContext;

template<typename T>
const T& unwrap(const T& value) noexcept
{ return value; }

template<typename T>
const T& unwrap(const boost::spirit::x3::forward_ast<T>& value) noexcept
{ return value.get(); }

template<typename Record, typename Fill>
urd::index_view<Record, Repository> intern(const AstContext& context, Fill&& fill)
{ return runir::kr::features::intern_record<Record>(context.repository.get<Repository>(), context.builders.description_logic, std::forward<Fill>(fill)); }

/// The record of Category and Tag, built by `fill`, wrapped in its constructor.
template<ConceptOrRoleTag Category, typename Tag, typename Fill>
ConstructorView<Category> make(const AstContext& context, Fill&& fill)
{
    const auto record = intern<typename record_of<Category>::template fn<SemanticFamily, Tag>>(context, std::forward<Fill>(fill));
    return intern<Constructor<Category>>(context, [&](auto& data) { urd::assign(data.variant, record); });
}

template<ConceptOrRoleTag Category>
constexpr std::size_t arity_of = std::same_as<Category, ConceptTag> ? 1 : 2;

/// The DL input of Category bound to a relation feature of its arity.
template<ConceptOrRoleTag Category, typename Node>
ConstructorView<Category>
bind_input(const Node& node, runir::kr::features::FeatureView<runir::kr::features::RelationTag> feature, const AstContext& context)
{
    if (const auto arity = runir::kr::features::arity(feature); arity != arity_of<Category>)
        context.diagnostics.throw_at(node,
                                     runir::kr::InvalidExpressionError(std::string("A ") + Category::keyword + " operand is a relation of arity "
                                                                       + std::to_string(arity_of<Category>) + ", not " + std::to_string(arity) + "."));
    const auto input = intern<runir::kr::description_logic::inputs::Input<Category>>(context, [&](auto& data) { data.feature = runir::kr::features::InputIdentifier<runir::kr::features::RelationTag>(feature.index().value); });
    return make<Category, InputTag>(context, [&](auto& data) { data.input = input.index(); });
}

ConstructorView<ConceptTag> build(const ast::ConceptConstructor& node, const AstContext& context);
ConstructorView<RoleTag> build(const ast::RoleConstructor& node, const AstContext& context);

/// An operand of Category: a DL expression of Category as it is, any other relation expression an input bound to its
/// feature.
template<ConceptOrRoleTag Category>
ConstructorView<Category> build_operand(const runir::kr::features::ast::RelationExpression& expression, const AstContext& context)
{
    using Other = std::conditional_t<std::same_as<Category, ConceptTag>, RoleTag, ConceptTag>;
    return boost::apply_visitor(
        [&]<typename Node>(const Node& node) -> ConstructorView<Category>
        {
            if constexpr (std::same_as<Node, ast::Constructor<Category>>)
                return build(node, context);
            else if constexpr (std::same_as<Node, ast::Constructor<Other>>)
                context.diagnostics.throw_at(node,
                                             runir::kr::InvalidExpressionError(std::string("A ") + Other::keyword + " where a " + Category::keyword
                                                                               + " is expected."));
            else
                return bind_input<Category>(node, runir::kr::features::build_feature(expression, context), context);
        },
        expression.get());
}

template<ConceptOrRoleTag Category>
ConstructorView<Category> operand(const runir::kr::features::ast::RelationOperand& node, const AstContext& context)
{ return build_operand<Category>(node.get(), context); }

ConstructorView<ConceptTag> build_node(const ast::ConceptBot&, const AstContext& context)
{ return make<ConceptTag, BotTag>(context, [](auto&) {}); }

ConstructorView<ConceptTag> build_node(const ast::ConceptTop&, const AstContext& context)
{ return make<ConceptTag, TopTag>(context, [](auto&) {}); }

/// c_atomic_state, c_atomic_goal, r_atomic_state, r_atomic_goal: an atom over a predicate of the arity of Category.
template<ConceptOrRoleTag Category, bool Goal, typename Node>
ConstructorView<Category> build_atom(const Node& node, const char* name, const AstContext& context)
{
    return runir::kr::features::resolve_predicate(context.domain,
                                                node.predicate_name,
                                                arity_of<Category>,
                                                name,
                                                context.diagnostics,
                                                [&]<typename T>(T, auto predicate)
                                                {
                                                    using AtomicTag = std::conditional_t<Goal, AtomicGoalTag<T>, AtomicStateTag<T>>;
                                                    return make<Category, AtomicTag>(context,
                                                                                     [&](auto& data)
                                                                                     {
                                                                                         urd::assign(data.predicate, predicate);
                                                                                         if constexpr (Goal)
                                                                                             data.polarity = node.polarity;
                                                                                     });
                                                });
}

ConstructorView<ConceptTag> build_node(const ast::ConceptAtomicState& node, const AstContext& context)
{ return build_atom<ConceptTag, false>(node, "ConceptAtomicState", context); }

ConstructorView<ConceptTag> build_node(const ast::ConceptAtomicGoal& node, const AstContext& context)
{ return build_atom<ConceptTag, true>(node, "ConceptAtomicGoal", context); }

ConstructorView<RoleTag> build_node(const ast::RoleAtomicState& node, const AstContext& context)
{ return build_atom<RoleTag, false>(node, "RoleAtomicState", context); }

ConstructorView<RoleTag> build_node(const ast::RoleAtomicGoal& node, const AstContext& context)
{ return build_atom<RoleTag, true>(node, "RoleAtomicGoal", context); }

/// A record of Category with two operands of the categories Left and Right.
template<ConceptOrRoleTag Category, typename Tag, ConceptOrRoleTag Left, ConceptOrRoleTag Right, typename Node>
ConstructorView<Category> build_binary(const Node& node, const AstContext& context)
{
    const auto left = operand<Left>(node.left_operand, context);
    const auto right = operand<Right>(node.right_operand, context);
    return make<Category, Tag>(context,
                               [&](auto& data)
                               {
                                   urd::assign(data.left_operand, left);
                                   urd::assign(data.right_operand, right);
                               });
}

/// A record of Category over a role and a concept qualifier.
template<ConceptOrRoleTag Category, typename Tag, typename Node>
ConstructorView<Category> build_qualified(const Node& node, const AstContext& context)
{
    const auto role = operand<RoleTag>(node.role, context);
    const auto qualifier = operand<ConceptTag>(node.qualifier, context);
    return make<Category, Tag>(context,
                               [&](auto& data)
                               {
                                   urd::assign(data.role, role);
                                   urd::assign(data.qualifier, qualifier);
                               });
}

/// A record of Category with one operand of Operand's category.
template<ConceptOrRoleTag Category, typename Tag, ConceptOrRoleTag Operand, typename Node>
ConstructorView<Category> build_unary(const Node& node, const AstContext& context)
{
    const auto argument = operand<Operand>(node.operand, context);
    return make<Category, Tag>(context, [&](auto& data) { urd::assign(data.operand, argument); });
}

ConstructorView<ConceptTag> build_node(const ast::ConceptIntersection& node, const AstContext& context)
{ return build_binary<ConceptTag, IntersectionTag, ConceptTag, ConceptTag>(node, context); }

ConstructorView<ConceptTag> build_node(const ast::ConceptUnion& node, const AstContext& context)
{ return build_binary<ConceptTag, UnionTag, ConceptTag, ConceptTag>(node, context); }

ConstructorView<ConceptTag> build_node(const ast::ConceptNegation& node, const AstContext& context)
{ return build_unary<ConceptTag, NegationTag, ConceptTag>(node, context); }

ConstructorView<ConceptTag> build_node(const ast::ConceptValueRestriction& node, const AstContext& context)
{ return build_qualified<ConceptTag, ValueRestrictionTag>(node, context); }

ConstructorView<ConceptTag> build_node(const ast::ConceptExistentialQuantification& node, const AstContext& context)
{ return build_qualified<ConceptTag, ExistentialQuantificationTag>(node, context); }

template<typename Tag, typename Node>
ConstructorView<ConceptTag> build_number_restriction(const Node& node, const AstContext& context)
{
    const auto role = operand<RoleTag>(node.role, context);
    return make<ConceptTag, Tag>(context,
                                 [&](auto& data)
                                 {
                                     data.n = node.n;
                                     urd::assign(data.role, role);
                                 });
}

ConstructorView<ConceptTag> build_node(const ast::ConceptAtLeastNumberRestriction& node, const AstContext& context)
{ return build_number_restriction<AtLeastNumberRestrictionTag>(node, context); }

ConstructorView<ConceptTag> build_node(const ast::ConceptAtMostNumberRestriction& node, const AstContext& context)
{ return build_number_restriction<AtMostNumberRestrictionTag>(node, context); }

ConstructorView<ConceptTag> build_node(const ast::ConceptExactNumberRestriction& node, const AstContext& context)
{ return build_number_restriction<ExactNumberRestrictionTag>(node, context); }

template<typename Tag, typename Node>
ConstructorView<ConceptTag> build_qualified_number_restriction(const Node& node, const AstContext& context)
{
    const auto role = operand<RoleTag>(node.role, context);
    const auto qualifier = operand<ConceptTag>(node.qualifier, context);
    return make<ConceptTag, Tag>(context,
                                 [&](auto& data)
                                 {
                                     data.n = node.n;
                                     urd::assign(data.role, role);
                                     urd::assign(data.qualifier, qualifier);
                                 });
}

ConstructorView<ConceptTag> build_node(const ast::ConceptQualifiedAtLeastNumberRestriction& node, const AstContext& context)
{ return build_qualified_number_restriction<QualifiedAtLeastNumberRestrictionTag>(node, context); }

ConstructorView<ConceptTag> build_node(const ast::ConceptQualifiedAtMostNumberRestriction& node, const AstContext& context)
{ return build_qualified_number_restriction<QualifiedAtMostNumberRestrictionTag>(node, context); }

ConstructorView<ConceptTag> build_node(const ast::ConceptQualifiedExactNumberRestriction& node, const AstContext& context)
{ return build_qualified_number_restriction<QualifiedExactNumberRestrictionTag>(node, context); }

ConstructorView<ConceptTag> build_node(const ast::ConceptRoleValueMap& node, const AstContext& context)
{ return build_binary<ConceptTag, RoleValueMapTag, RoleTag, RoleTag>(node, context); }

ConstructorView<ConceptTag> build_node(const ast::ConceptAgreement& node, const AstContext& context)
{ return build_binary<ConceptTag, AgreementTag, RoleTag, RoleTag>(node, context); }

ConstructorView<ConceptTag> build_node(const ast::ConceptRoleFillers& node, const AstContext& context)
{
    const auto role = operand<RoleTag>(node.role, context);
    return make<ConceptTag, RoleFillersTag>(context,
                                            [&](auto& data)
                                            {
                                                urd::assign(data.role, role);
                                                runir::kr::features::append_objects(context.domain, node.object_names, context.diagnostics, data.objects);
                                            });
}

ConstructorView<ConceptTag> build_node(const ast::ConceptOneOf& node, const AstContext& context)
{
    return make<ConceptTag, OneOfTag>(
        context,
        [&](auto& data) { runir::kr::features::append_objects(context.domain, node.object_names, context.diagnostics, data.objects); });
}

ConstructorView<ConceptTag> build_node(const ast::ConceptNominal& node, const AstContext& context)
{
    const auto object = runir::kr::features::require_object(context.domain, node.object_name, context.diagnostics);
    return make<ConceptTag, NominalTag>(context, [&](auto& data) { urd::assign(data.object, object); });
}

ConstructorView<RoleTag> build_node(const ast::RoleUniversal&, const AstContext& context)
{ return make<RoleTag, UniversalTag>(context, [](auto&) {}); }

ConstructorView<RoleTag> build_node(const ast::RoleIntersection& node, const AstContext& context)
{ return build_binary<RoleTag, IntersectionTag, RoleTag, RoleTag>(node, context); }

ConstructorView<RoleTag> build_node(const ast::RoleUnion& node, const AstContext& context)
{ return build_binary<RoleTag, UnionTag, RoleTag, RoleTag>(node, context); }

ConstructorView<RoleTag> build_node(const ast::RoleComposition& node, const AstContext& context)
{ return build_binary<RoleTag, CompositionTag, RoleTag, RoleTag>(node, context); }

ConstructorView<RoleTag> build_node(const ast::RoleComplement& node, const AstContext& context)
{ return build_unary<RoleTag, ComplementTag, RoleTag>(node, context); }

ConstructorView<RoleTag> build_node(const ast::RoleInverse& node, const AstContext& context)
{ return build_unary<RoleTag, InverseTag, RoleTag>(node, context); }

ConstructorView<RoleTag> build_node(const ast::RoleTransitiveClosure& node, const AstContext& context)
{ return build_unary<RoleTag, TransitiveClosureTag, RoleTag>(node, context); }

ConstructorView<RoleTag> build_node(const ast::RoleReflexiveTransitiveClosure& node, const AstContext& context)
{ return build_unary<RoleTag, ReflexiveTransitiveClosureTag, RoleTag>(node, context); }

ConstructorView<RoleTag> build_node(const ast::RoleRestriction& node, const AstContext& context)
{ return build_qualified<RoleTag, RestrictionTag>(node, context); }

ConstructorView<RoleTag> build_node(const ast::RoleIdentity& node, const AstContext& context)
{ return build_unary<RoleTag, IdentityTag, ConceptTag>(node, context); }

ConstructorView<ConceptTag> build(const ast::ConceptConstructor& node, const AstContext& context)
{ return boost::apply_visitor([&](const auto& alternative) { return build_node(unwrap(alternative), context); }, node.get()); }

ConstructorView<RoleTag> build(const ast::RoleConstructor& node, const AstContext& context)
{ return boost::apply_visitor([&](const auto& alternative) { return build_node(unwrap(alternative), context); }, node.get()); }

}  // namespace

ConstructorView<ConceptTag> build_constructor(const ast::ConceptConstructor& node, const AstContext& context) { return build(node, context); }

ConstructorView<RoleTag> build_constructor(const ast::RoleConstructor& node, const AstContext& context) { return build(node, context); }

template<ConceptOrRoleTag Category>
ConstructorView<Category> build_expression(const runir::kr::features::ast::RelationExpression& node, const AstContext& context)
{ return build_operand<Category>(node, context); }

template<ConceptOrRoleTag Category>
runir::kr::features::FeatureView<runir::kr::features::RelationTag>
intern_feature(ConstructorView<Category> constructor, std::string_view symbol, runir::kr::features::Repository& repository, runir::kr::features::Builder& builder)
{
    using Feature = runir::kr::features::Feature<runir::kr::features::RelationTag>;
    auto bound = std::optional<urd::index<Feature>> {};
    std::visit(
        [&]<typename Concrete>(Concrete concrete)
        {
            if constexpr (requires { concrete.input(); })
                bound = concrete.input().feature().index();
        },
        constructor.variant());
    if (bound)
        return runir::kr::features::named_feature(repository.view(*bound), symbol, repository, builder);
    auto data = runir::kr::features::checkout<ConcreteFeature<runir::kr::features::RelationTag>>(builder);
    urd::assign(data->expression, constructor);
    return runir::kr::features::intern_concrete_feature<runir::kr::features::RelationTag>(repository.insert(*data, builder).first, symbol, repository, builder);
}

template ConstructorView<ConceptTag> build_expression(const runir::kr::features::ast::RelationExpression&, const AstContext&);
template ConstructorView<RoleTag> build_expression(const runir::kr::features::ast::RelationExpression&, const AstContext&);
template runir::kr::features::FeatureView<runir::kr::features::RelationTag> intern_feature(ConstructorView<ConceptTag>, std::string_view, runir::kr::features::Repository&, runir::kr::features::Builder&);
template runir::kr::features::FeatureView<runir::kr::features::RelationTag> intern_feature(ConstructorView<RoleTag>, std::string_view, runir::kr::features::Repository&, runir::kr::features::Builder&);

}  // namespace runir::kr::description_logic::outputs
