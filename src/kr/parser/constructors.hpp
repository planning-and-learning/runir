// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_PARSER_CONSTRUCTORS_HPP_
#define RUNIR_SRC_KR_PARSER_CONSTRUCTORS_HPP_

#include "kr/parser/resolution.hpp"
#include "runir/kr/description_logic/syntax/grammar/ast/ast.hpp"
#include "runir/kr/description_logic/syntax/grammar/repository.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/relational/expression/syntax/repository.hpp"

#include <boost/spirit/home/x3/support/ast/variant.hpp>
#include <boost/variant/apply_visitor.hpp>
#include <stdexcept>
#include <type_traits>
#include <urd/config.hpp>
#include <urd/elements/children.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <yggdrasil/formalism/builder.hpp>

namespace runir::kr::parser::constructors
{

struct SemanticTarget
{
    using Family = runir::kr::description_logic::SemanticFamily;

    template<runir::kr::description_logic::CategoryTag Category>
    using Constructor = runir::kr::description_logic::Constructor<Category>;

    template<runir::kr::description_logic::CategoryTag Category>
    using ParsedConstructor = runir::kr::description_logic::ConstructorView<Category>;
};

struct GrammarTarget
{
    using Family = runir::kr::description_logic::grammar::GrammarFamily;

    template<runir::kr::description_logic::CategoryTag Category>
    using Constructor = runir::kr::description_logic::grammar::Constructor<Category>;

    /// A grammar constructor is not interned: it is its concrete constructor, read as a child (a builder's field
    /// takes it as it is).
    template<runir::kr::description_logic::CategoryTag Category>
    using ParsedConstructor =
        urd::child_variant<runir::kr::description_logic::RecordTypes<runir::kr::description_logic::grammar::GrammarFamily, Category>, runir::kr::description_logic::grammar::Repository>;
};

template<typename Context, typename Tag>
using TargetConcept = runir::kr::description_logic::Concept<typename Context::Target::Family, Tag>;

template<typename Context, typename Tag>
using TargetRole = runir::kr::description_logic::Role<typename Context::Target::Family, Tag>;

template<typename T>
const T& unwrap(const T& value URD_LIFETIMEBOUND) noexcept
{ return value; }

template<typename T>
const T& unwrap(const boost::spirit::x3::forward_ast<T>& value) noexcept
{ return value.get(); }

template<typename T>
struct UnwrapTraits
{
    using Type = T;
};

template<typename T>
struct UnwrapTraits<boost::spirit::x3::forward_ast<T>>
{
    using Type = T;
};

/// The type `unwrap` returns a reference to.
template<typename T>
using Unwrapped = typename UnwrapTraits<T>::Type;

template<typename T, typename Context>
auto checkout(const Context& context)
{ return ygg::formalism::checkout<T>(context.builder()); }

/// Writes what a parse gives into a builder's member: a built form (a grammar constructor's) as it is, a view (an
/// interned constructor's) as the member stores it, its key (urd::store).
template<typename M, typename P>
void take(M& member, P&& parsed)
{
    if constexpr (std::is_assignable_v<M&, P&&>)
        member = std::forward<P>(parsed);
    else
        urd::assign(member, parsed);
}

template<typename Context, typename T>
auto intern(const Context& context, urd::builder<T, typename Context::Repository>& built)
{ return context.repository().insert(built, context.builder()).first; }

/// A semantic constructor is interned; a grammar constructor is stored as it is.
template<runir::kr::description_logic::CategoryTag Category, typename Context, typename T>
auto intern_constructor(const Context& context, urd::index<T> index)
{
    using Constructor = typename Context::Target::template Constructor<Category>;
    if constexpr (urd::FlatVariant<Constructor>)
    {
        auto result = typename Context::Target::template ParsedConstructor<Category>();
        take(result, context.repository().view(index));
        return result;
    }
    else
    {
        auto data = checkout<Constructor>(context);
        take(data->variant, context.repository().view(index));
        return intern(context, *data);
    }
}

template<runir::kr::description_logic::CategoryTag Category, typename Context>
auto parse_constructor(const runir::kr::description_logic::grammar::ast::Constructor<Category>& node, tyr::formalism::DomainView domain, const Context& context) ->
    typename Context::Target::template ParsedConstructor<Category>;

using QueryView = runir::kr::relational::expression::QueryView<>;

template<typename Tag, typename Context>
auto intern_query(const Context& context, urd::index<runir::kr::relational::expression::Query<Tag>> index)
{
    auto data = checkout<runir::kr::relational::expression::Query<>>(context);
    take(data->variant, context.repository().view(index));
    return intern(context, *data);
}

template<typename Context>
auto parse_column(const runir::kr::description_logic::grammar::ast::Identifier& name, const Context& context)
{
    auto data = checkout<runir::kr::relational::expression::QueryColumn>(context);
    data->name = name.text;
    return intern(context, *data);
}

template<typename Context>
auto parse_columns(const urd::Store<urd::sequence<runir::kr::description_logic::grammar::ast::Identifier>>& names, const Context& context)
{
    urd::Store<urd::sequence<urd::child<runir::kr::relational::expression::QueryColumn, typename Context::Repository>>> columns;
    for (const auto& name : names)
        take(columns.emplace_back(), parse_column(name, context));
    return columns;
}

template<typename Context>
QueryView parse(const runir::kr::description_logic::grammar::ast::Query& node, tyr::formalism::DomainView domain, const Context& context);

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::QueryAtomicState& node, tyr::formalism::DomainView domain, const Context& context)
{
    return runir::kr::parser::resolve_predicate(domain,
                                                node.predicate_name,
                                                node.columns.size(),
                                                "q_atomic_state",
                                                context.diagnostics(),
                                                [&]<typename T>(T, auto predicate)
                                                {
                                                    auto data = checkout<runir::kr::relational::expression::Query<runir::kr::relational::expression::AtomicStateTag<T>>>(context);
                                                    take(data->predicate, std::move(predicate));
                                                    data->columns = parse_columns(node.columns, context);
                                                    return intern_query(context, intern(context, *data).index());
                                                });
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::QueryAtomicGoal& node, tyr::formalism::DomainView domain, const Context& context)
{
    return runir::kr::parser::resolve_predicate(domain,
                                                node.predicate_name,
                                                node.columns.size(),
                                                "q_atomic_goal",
                                                context.diagnostics(),
                                                [&]<typename T>(T, auto predicate)
                                                {
                                                    auto data = checkout<runir::kr::relational::expression::Query<runir::kr::relational::expression::AtomicGoalTag<T>>>(context);
                                                    take(data->predicate, std::move(predicate));
                                                    data->polarity = node.polarity;
                                                    data->columns = parse_columns(node.columns, context);
                                                    return intern_query(context, intern(context, *data).index());
                                                });
}

template<typename Tag, typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::QueryBinary<Tag>& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto lhs = parse(node.left_operand.get(), domain, context);
    auto rhs = parse(node.right_operand.get(), domain, context);
    auto data = checkout<runir::kr::relational::expression::Query<Tag>>(context);
    take(data->left_operand, std::move(lhs));
    take(data->right_operand, std::move(rhs));
    return intern_query(context, intern(context, *data).index());
}

template<typename Tag, typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::QueryColumns<Tag>& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto arg = parse(node.operand.get(), domain, context);
    auto data = checkout<runir::kr::relational::expression::Query<Tag>>(context);
    take(data->operand, std::move(arg));
    data->columns = parse_columns(node.columns, context);
    return intern_query(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::QueryGenericJoin& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto data = checkout<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryGenericJoinTag>>(context);
    for (const auto& arg : node.args)
        take(data->args.emplace_back(), parse(arg.get(), domain, context));
    data->variable_order = parse_columns(node.variable_order, context);
    data->output_order = parse_columns(node.output_order, context);
    return intern_query(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::QueryEmpty& node, tyr::formalism::DomainView, const Context& context)
{
    auto data = checkout<runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryEmptyTag>>(context);
    data->columns = parse_columns(node.columns, context);
    return intern_query(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::QuerySelectEqual& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto arg = parse(node.operand.get(), domain, context);
    auto data = checkout<runir::kr::relational::expression::Query<runir::kr::relational::expression::QuerySelectEqualTag>>(context);
    take(data->operand, std::move(arg));
    take(data->left_column, parse_column(node.left_column, context));
    take(data->right_column, parse_column(node.right_column, context));
    return intern_query(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::QuerySelectValue& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto arg = parse(node.operand.get(), domain, context);
    auto object = runir::kr::parser::require_object(domain, node.object_name, context.diagnostics());
    auto data = checkout<runir::kr::relational::expression::Query<runir::kr::relational::expression::QuerySelectValueTag>>(context);
    take(data->operand, std::move(arg));
    take(data->column, parse_column(node.column, context));
    take(data->object, std::move(object));
    return intern_query(context, intern(context, *data).index());
}

template<typename Context>
QueryView parse(const runir::kr::description_logic::grammar::ast::Query& node, tyr::formalism::DomainView domain, const Context& context)
{
    return boost::apply_visitor(
        [&](const auto& value) -> QueryView
        {
            const auto& concrete = unwrap(value);
            try
            {
                return parse(concrete, domain, context);
            }
            catch (const runir::kr::InvalidExpressionError& error)
            {
                if (error.diagnostic().location)
                    throw;
                context.diagnostics().throw_at(concrete, runir::kr::InvalidExpressionError(error.message()));
            }
            catch (const std::logic_error& error)
            {
                context.diagnostics().throw_at(concrete, runir::kr::InvalidExpressionError(error.what()));
            }
        },
        node.get());
}

/// c_project and r_project read a query through a relational feature, which only a module's or a classifier's features
/// have (ext_constructors parses them there).
template<runir::kr::description_logic::CategoryTag Category, typename Context>
[[noreturn]] void throw_projection_outside_module(const runir::kr::description_logic::grammar::ast::Constructor<Category, runir::kr::relational::expression::ProjectTag>& node,
                                                  const Context& context)
{
    context.diagnostics().throw_at(node,
                                   runir::kr::InvalidExpressionError(std::string(std::same_as<Category, runir::kr::description_logic::ConceptTag>
                                                                                     ? runir::kr::relational::expression::ConceptProjectSyntaxTag::keyword
                                                                                     : runir::kr::relational::expression::RoleProjectSyntaxTag::keyword)
                                                                     + " reads a query, not a DL constructor: it is supported only in a module's or a classifier's features."));
}

template<runir::kr::description_logic::CategoryTag Category, typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::Constructor<Category, runir::kr::relational::expression::ProjectTag>& node,
           tyr::formalism::DomainView,
           const Context& context) -> typename Context::Target::template ParsedConstructor<Category>
{
    throw_projection_outside_module(node, context);
}


template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptBot&, tyr::formalism::DomainView, const Context& context)
{
    auto data = checkout<TargetConcept<Context, runir::kr::description_logic::BotTag>>(context);
    return intern_constructor<runir::kr::description_logic::ConceptTag>(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptTop&, tyr::formalism::DomainView, const Context& context)
{
    auto data = checkout<TargetConcept<Context, runir::kr::description_logic::TopTag>>(context);
    return intern_constructor<runir::kr::description_logic::ConceptTag>(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptAtomicState& node, tyr::formalism::DomainView domain, const Context& context)
{
    return runir::kr::parser::resolve_predicate(domain,
                                                node.predicate_name,
                                                1,
                                                "ConceptAtomicState",
                                                context.diagnostics(),
                                                [&]<typename T>(T, auto predicate)
                                                {
                                                    auto data = checkout<TargetConcept<Context, runir::kr::description_logic::AtomicStateTag<T>>>(context);
                                                    take(data->predicate, std::move(predicate));
                                                    return intern_constructor<runir::kr::description_logic::ConceptTag>(context, intern(context, *data).index());
                                                });
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptAtomicGoal& node, tyr::formalism::DomainView domain, const Context& context)
{
    return runir::kr::parser::resolve_predicate(domain,
                                                node.predicate_name,
                                                1,
                                                "ConceptAtomicGoal",
                                                context.diagnostics(),
                                                [&]<typename T>(T, auto predicate)
                                                {
                                                    auto data = checkout<TargetConcept<Context, runir::kr::description_logic::AtomicGoalTag<T>>>(context);
                                                    take(data->predicate, std::move(predicate));
                                                    data->polarity = node.polarity;
                                                    return intern_constructor<runir::kr::description_logic::ConceptTag>(context, intern(context, *data).index());
                                                });
}

template<typename Tag, typename Ast, typename Context>
auto parse_binary_concept(const Ast& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto left = parse(node.left_operand, domain, context);
    auto right = parse(node.right_operand, domain, context);
    auto data = checkout<TargetConcept<Context, Tag>>(context);
    take(data->left_operand, std::move(left));
    take(data->right_operand, std::move(right));
    return intern_constructor<runir::kr::description_logic::ConceptTag>(context, intern(context, *data).index());
}

template<typename Tag, typename Ast, typename Context>
auto parse_quantification_concept(const Ast& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto role = parse(node.role, domain, context);
    auto qualifier = parse(node.qualifier, domain, context);
    auto data = checkout<TargetConcept<Context, Tag>>(context);
    take(data->role, std::move(role));
    take(data->qualifier, std::move(qualifier));
    return intern_constructor<runir::kr::description_logic::ConceptTag>(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptIntersection& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_binary_concept<runir::kr::description_logic::IntersectionTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptUnion& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_binary_concept<runir::kr::description_logic::UnionTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptValueRestriction& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_quantification_concept<runir::kr::description_logic::ValueRestrictionTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptExistentialQuantification& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_quantification_concept<runir::kr::description_logic::ExistentialQuantificationTag>(node, domain, context); }

template<typename Tag, typename Ast, typename Context>
auto parse_number_restriction_concept(const Ast& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto role = parse(node.role, domain, context);
    auto data = checkout<TargetConcept<Context, Tag>>(context);
    data->n = node.n;
    take(data->role, std::move(role));
    return intern_constructor<runir::kr::description_logic::ConceptTag>(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptAtLeastNumberRestriction& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_number_restriction_concept<runir::kr::description_logic::AtLeastNumberRestrictionTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptAtMostNumberRestriction& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_number_restriction_concept<runir::kr::description_logic::AtMostNumberRestrictionTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptExactNumberRestriction& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_number_restriction_concept<runir::kr::description_logic::ExactNumberRestrictionTag>(node, domain, context); }

template<typename Tag, typename Ast, typename Context>
auto parse_qualified_number_restriction_concept(const Ast& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto role = parse(node.role, domain, context);
    auto qualifier = parse(node.qualifier, domain, context);
    auto data = checkout<TargetConcept<Context, Tag>>(context);
    data->n = node.n;
    take(data->role, std::move(role));
    take(data->qualifier, std::move(qualifier));
    return intern_constructor<runir::kr::description_logic::ConceptTag>(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptQualifiedAtLeastNumberRestriction& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_qualified_number_restriction_concept<runir::kr::description_logic::QualifiedAtLeastNumberRestrictionTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptQualifiedAtMostNumberRestriction& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_qualified_number_restriction_concept<runir::kr::description_logic::QualifiedAtMostNumberRestrictionTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptQualifiedExactNumberRestriction& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_qualified_number_restriction_concept<runir::kr::description_logic::QualifiedExactNumberRestrictionTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptRoleValueMap& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_binary_concept<runir::kr::description_logic::RoleValueMapTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptAgreement& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_binary_concept<runir::kr::description_logic::AgreementTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptRoleFillers& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto role = parse(node.role, domain, context);
    auto data = checkout<TargetConcept<Context, runir::kr::description_logic::RoleFillersTag>>(context);
    take(data->role, std::move(role));
    runir::kr::parser::append_objects(domain, node.object_names, context.diagnostics(), data->objects);
    return intern_constructor<runir::kr::description_logic::ConceptTag>(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptOneOf& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto data = checkout<TargetConcept<Context, runir::kr::description_logic::OneOfTag>>(context);
    runir::kr::parser::append_objects(domain, node.object_names, context.diagnostics(), data->objects);
    return intern_constructor<runir::kr::description_logic::ConceptTag>(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptNegation& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto operand = parse(node.operand, domain, context);
    auto data = checkout<TargetConcept<Context, runir::kr::description_logic::NegationTag>>(context);
    take(data->operand, std::move(operand));
    return intern_constructor<runir::kr::description_logic::ConceptTag>(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::ConceptNominal& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto data = checkout<TargetConcept<Context, runir::kr::description_logic::NominalTag>>(context);
    take(data->object, runir::kr::parser::require_object(domain, node.object_name, context.diagnostics()));
    return intern_constructor<runir::kr::description_logic::ConceptTag>(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::RoleUniversal&, tyr::formalism::DomainView, const Context& context)
{
    auto data = checkout<TargetRole<Context, runir::kr::description_logic::UniversalTag>>(context);
    return intern_constructor<runir::kr::description_logic::RoleTag>(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::RoleAtomicState& node, tyr::formalism::DomainView domain, const Context& context)
{
    return runir::kr::parser::resolve_predicate(domain,
                                                node.predicate_name,
                                                2,
                                                "RoleAtomicState",
                                                context.diagnostics(),
                                                [&]<typename T>(T, auto predicate)
                                                {
                                                    auto data = checkout<TargetRole<Context, runir::kr::description_logic::AtomicStateTag<T>>>(context);
                                                    take(data->predicate, std::move(predicate));
                                                    return intern_constructor<runir::kr::description_logic::RoleTag>(context, intern(context, *data).index());
                                                });
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::RoleAtomicGoal& node, tyr::formalism::DomainView domain, const Context& context)
{
    return runir::kr::parser::resolve_predicate(domain,
                                                node.predicate_name,
                                                2,
                                                "RoleAtomicGoal",
                                                context.diagnostics(),
                                                [&]<typename T>(T, auto predicate)
                                                {
                                                    auto data = checkout<TargetRole<Context, runir::kr::description_logic::AtomicGoalTag<T>>>(context);
                                                    take(data->predicate, std::move(predicate));
                                                    data->polarity = node.polarity;
                                                    return intern_constructor<runir::kr::description_logic::RoleTag>(context, intern(context, *data).index());
                                                });
}

template<typename Tag, typename Ast, typename Context>
auto parse_binary_role(const Ast& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto left = parse(node.left_operand, domain, context);
    auto right = parse(node.right_operand, domain, context);
    auto data = checkout<TargetRole<Context, Tag>>(context);
    take(data->left_operand, std::move(left));
    take(data->right_operand, std::move(right));
    return intern_constructor<runir::kr::description_logic::RoleTag>(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::RoleIntersection& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_binary_role<runir::kr::description_logic::IntersectionTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::RoleUnion& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_binary_role<runir::kr::description_logic::UnionTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::RoleComposition& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_binary_role<runir::kr::description_logic::CompositionTag>(node, domain, context); }

template<typename Tag, typename Ast, typename Context>
auto parse_unary_role(const Ast& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto operand = parse(node.operand, domain, context);
    auto data = checkout<TargetRole<Context, Tag>>(context);
    take(data->operand, std::move(operand));
    return intern_constructor<runir::kr::description_logic::RoleTag>(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::RoleComplement& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_unary_role<runir::kr::description_logic::ComplementTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::RoleInverse& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_unary_role<runir::kr::description_logic::InverseTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::RoleTransitiveClosure& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_unary_role<runir::kr::description_logic::TransitiveClosureTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::RoleReflexiveTransitiveClosure& node, tyr::formalism::DomainView domain, const Context& context)
{ return parse_unary_role<runir::kr::description_logic::ReflexiveTransitiveClosureTag>(node, domain, context); }

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::RoleRestriction& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto role = parse(node.role, domain, context);
    auto qualifier = parse(node.qualifier, domain, context);
    auto data = checkout<TargetRole<Context, runir::kr::description_logic::RestrictionTag>>(context);
    take(data->role, std::move(role));
    take(data->qualifier, std::move(qualifier));
    return intern_constructor<runir::kr::description_logic::RoleTag>(context, intern(context, *data).index());
}

template<typename Context>
auto parse(const runir::kr::description_logic::grammar::ast::RoleIdentity& node, tyr::formalism::DomainView domain, const Context& context)
{
    auto operand = parse(node.operand, domain, context);
    auto data = checkout<TargetRole<Context, runir::kr::description_logic::IdentityTag>>(context);
    take(data->operand, std::move(operand));
    return intern_constructor<runir::kr::description_logic::RoleTag>(context, intern(context, *data).index());
}

template<runir::kr::description_logic::CategoryTag Category, typename Context>
auto parse_constructor(const runir::kr::description_logic::grammar::ast::Constructor<Category>& node, tyr::formalism::DomainView domain, const Context& context) ->
    typename Context::Target::template ParsedConstructor<Category>
{
    return boost::apply_visitor([&](const auto& arg) { return parse(unwrap(arg), domain, context); }, node.get());
}

}  // namespace runir::kr::parser::constructors

#endif
