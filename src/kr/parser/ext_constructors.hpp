// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_PARSER_EXT_CONSTRUCTORS_HPP_
#define RUNIR_SRC_KR_PARSER_EXT_CONSTRUCTORS_HPP_

#include "kr/parser/constructors.hpp"
#include "kr/parser/datalog.hpp"
#include "runir/kr/features/syntax/arity.hpp"
#include "runir/kr/indexicals/adaptors/syntax/text.hpp"
#include "runir/kr/arithmetic/adaptors/syntax/feature_builder.hpp"
#include "runir/kr/arithmetic/syntax/builder.hpp"
#include "runir/kr/measures/adaptors/syntax/feature_builder.hpp"
#include "runir/kr/measures/syntax/repository.hpp"
#include "runir/kr/propositional/adaptors/syntax/feature_builder.hpp"
#include "runir/kr/propositional/syntax/builder.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/relational/adaptors/syntax/feature_builder.hpp"
#include "runir/kr/relational/expression/syntax/repository.hpp"
#include <yggdrasil/diagnostics/x3.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <urd/repr/maps/std_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::parser::ext_constructors
{

using constructors::intern;
using constructors::intern_constructor;
using constructors::parse;
using constructors::parse_constructor;
using constructors::unwrap;
using constructors::Unwrapped;

template<typename Entity>
struct ReferenceTable
{
    urd::Store<urd::map<std::string, urd::index<Entity>>, urd::stable_refs> by_name;
    urd::Store<urd::sequence<urd::index<Entity>>> by_identifier;
};

struct ModuleReferences
{
    ReferenceTable<runir::kr::indexicals::Argument<runir::kr::description_logic::ConceptTag>> concept_arguments;
    ReferenceTable<runir::kr::indexicals::Argument<runir::kr::description_logic::RoleTag>> role_arguments;
    ReferenceTable<runir::kr::indexicals::Argument<runir::kr::description_logic::BooleanTag>> boolean_arguments;
    ReferenceTable<runir::kr::indexicals::Argument<runir::kr::description_logic::NumericalTag>> numerical_arguments;
    ReferenceTable<runir::kr::indexicals::Register<runir::kr::description_logic::ConceptTag>> concept_registers;
    ReferenceTable<runir::kr::indexicals::Register<runir::kr::description_logic::RoleTag>> role_registers;
    /// The module's features by name and its :datalog section, while the module is parsed.
    datalog::FeatureResolver* features = nullptr;
    datalog::DatalogSection* datalog = nullptr;
    /// The features repository of the module's repository, and its builder: the features registers and arguments are
    /// bound to, and their languages' expressions, go there.
    runir::kr::features::Repository* repository = nullptr;
    runir::kr::features::Builder* builder = nullptr;
};

/// What a language binds: classifiers bind neither registers nor arguments.
struct LanguageCapabilities
{
    const char* language;
    bool registers;
    bool arguments;
};

inline constexpr auto all_capabilities = LanguageCapabilities { "policy module DL expressions", true, true };

class ConstructorContext
{
    runir::kr::description_logic::Repository* m_repository;
    runir::kr::description_logic::Builder* m_builder;
    const ygg::diagnostics::DiagnosticContext* m_diagnostics;
    const ModuleReferences* m_references;
    LanguageCapabilities m_capabilities;

public:
    using Target = runir::kr::parser::constructors::SemanticTarget;
    using Repository = runir::kr::description_logic::Repository;

    ConstructorContext(runir::kr::description_logic::Repository& repository,
                       runir::kr::description_logic::Builder& builder,
                       const ygg::diagnostics::DiagnosticContext& diagnostics,
                       const ModuleReferences* references,
                       LanguageCapabilities capabilities = all_capabilities) noexcept :
        m_repository(&repository),
        m_builder(&builder),
        m_diagnostics(&diagnostics),
        m_references(references),
        m_capabilities(capabilities)
    {
    }

    [[nodiscard]] runir::kr::description_logic::Repository& repository() const noexcept { return *m_repository; }

    [[nodiscard]] runir::kr::description_logic::Builder& builder() const noexcept { return *m_builder; }

    [[nodiscard]] const ygg::diagnostics::DiagnosticContext& diagnostics() const noexcept { return *m_diagnostics; }

    [[nodiscard]] const ModuleReferences* references() const noexcept { return m_references; }

    [[nodiscard]] const LanguageCapabilities& capabilities() const noexcept { return m_capabilities; }
};

/// The feature a bare name refers to.
inline datalog::FeatureReference resolve_feature(const runir::kr::description_logic::grammar::ast::Identifier& name, const ConstructorContext& context)
{
    const auto* references = context.references();
    if (!references || !references->features)
        context.diagnostics().throw_at(
            name,
            runir::kr::InvalidExpressionError(std::string("Feature names are not supported in ") + context.capabilities().language + "."));
    const auto feature = references->features->resolve(name);
    if (!feature)
        context.diagnostics().throw_at(name, runir::kr::UndefinedSymbolError("feature", name.text));
    return *feature;
}

template<typename Node>
void require_registers(const Node& node, const ConstructorContext& context)
{
    if (!context.capabilities().registers)
        context.diagnostics().throw_at(
            node,
            runir::kr::InvalidExpressionError(std::string("Registers are not supported in ") + context.capabilities().language + "."));
}

template<typename Node>
void require_arguments(const Node& node, const ConstructorContext& context)
{
    if (!context.capabilities().arguments)
        context.diagnostics().throw_at(
            node,
            runir::kr::InvalidExpressionError(std::string("Arguments are not supported in ") + context.capabilities().language + "."));
}

template<runir::kr::description_logic::CategoryTag Category>
inline auto parse(const runir::kr::description_logic::grammar::ast::ConstructorOrNonTerminal<Category>& node,
                  tyr::formalism::DomainView domain,
                  const ConstructorContext& context) -> runir::kr::description_logic::ConstructorView<Category>
{
    return boost::apply_visitor(
        [&]<typename Value>(const Value& value) -> runir::kr::description_logic::ConstructorView<Category>
        {
            const auto& unwrapped = unwrap(value);
            if constexpr (std::same_as<Unwrapped<Value>, runir::kr::description_logic::grammar::ast::NonTerminal<Category>>)
                context.diagnostics().throw_at(
                    unwrapped.name,
                    runir::kr::InvalidExpressionError(std::string(context.capabilities().language) + " cannot reference grammar nonterminals."));
            else if constexpr (std::same_as<Unwrapped<Value>, runir::kr::description_logic::grammar::ast::FeatureName>)
            {
                const auto feature = resolve_feature(unwrapped.name, context);
                if (const auto* index = std::get_if<urd::index<runir::kr::description_logic::Constructor<Category>>>(&feature))
                    return context.repository().view(*index);
                if (const auto read = read_feature<Category>(feature, context))
                    return context.repository().view(*read);
                context.diagnostics().throw_at(
                    unwrapped.name,
                    runir::kr::InvalidExpressionError("Feature `" + unwrapped.name.text + "` is not a " + Category::name + " feature."));
            }
            else
                return parse_constructor(unwrapped, domain, context);
        },
        node.get());
}

template<typename Entity, typename Reference>
urd::index<Entity> resolve_reference(const Reference& reference, const ReferenceTable<Entity>& declarations, const char* kind, const ConstructorContext& context)
{
    return boost::apply_visitor(
        [&]<typename Concrete>(const Concrete& concrete) -> urd::index<Entity>
        {
            if constexpr (std::same_as<Concrete, runir::kr::description_logic::grammar::ast::NumericReference>)
            {
                if (concrete.value >= declarations.by_identifier.size())
                    context.diagnostics().throw_at(concrete, runir::kr::UndefinedSymbolError(kind, std::to_string(concrete.value)));
                return declarations.by_identifier[concrete.value];
            }
            else
            {
                const auto it = declarations.by_name.find(concrete.text);
                if (it == declarations.by_name.end())
                    context.diagnostics().throw_at(concrete, runir::kr::UndefinedSymbolError(kind, concrete.text));
                return it->second;
            }
        },
        reference.get());
}

/// The module's references, which registers and arguments need: a module declares them, and its repository holds
/// the features they are bound to.
template<typename Node>
const ModuleReferences& require_module(const Node& node, const char* kind, const ConstructorContext& context)
{
    const auto* references = context.references();
    if (!references || !references->repository)
        context.diagnostics().throw_at(node,
                                       runir::kr::InvalidExpressionError(std::string(kind) + " are only supported within a module ("
                                                                         + context.capabilities().language + ")."));
    return *references;
}

/// The DL input of Category bound to a feature of the module's repository.
template<runir::kr::description_logic::CategoryTag Category>
auto bind_feature_input(urd::index<runir::kr::features::Feature<runir::kr::features::feature_category_t<Category>>> feature, const ConstructorContext& context)
{
    auto input_data = runir::kr::description_logic::checkout<runir::kr::description_logic::Input<Category>>(context.builder());
    input_data->feature = runir::kr::description_logic::InputIdentifier<Category>(feature.value);
    auto data = runir::kr::description_logic::checkout<typename runir::kr::description_logic::record_of<Category>::template fn<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::InputTag>>(
        context.builder());
    data->input = intern(context, *input_data).index();
    return intern_constructor<Category>(context, intern(context, *data).index());
}

/// The DL input a register or argument is bound to: its indexical feature (anonymous, interned in the module's
/// repository) names it, its text and identifier the input's.
template<runir::kr::features::FeatureTag FeatureTag, typename Reference>
urd::index<runir::kr::features::Feature<FeatureTag>> intern_indexical_feature(urd::index<Reference> reference, const ModuleReferences& references)
{
    auto& repository = *references.repository;
    auto& builder = *references.builder;
    auto concrete_data = runir::kr::features::checkout<runir::kr::indexicals::adaptors::ConcreteFeature<FeatureTag>>(builder);
    concrete_data->reference = reference;
    const auto concrete = repository.insert(*concrete_data, builder).first;
    auto feature_data = runir::kr::features::checkout<runir::kr::features::Feature<FeatureTag>>(builder);
    urd::assign(feature_data->variant, concrete);
    return repository.insert(*feature_data, builder).first.index();
}

template<runir::kr::description_logic::CategoryTag Category, typename Reference>
auto bind_input(urd::index<Reference> reference, const ModuleReferences& references, const ConstructorContext& context)
{ return bind_feature_input<Category>(intern_indexical_feature<runir::kr::features::feature_category_t<Category>>(reference, references), context); }

/// The DL constructor of Category that reads a feature that is not DL's (a Datalog head's), through an input; a set of
/// object tuples is read as a concept (arity 1) or a role (arity 2). Nullopt where the feature is not of Category.
template<runir::kr::description_logic::CategoryTag Category>
std::optional<urd::index<runir::kr::description_logic::Constructor<Category>>> read_feature(const datalog::FeatureReference& reference, const ConstructorContext& context)
{
    using FeatureTag = runir::kr::features::feature_category_t<Category>;
    const auto* feature = std::get_if<urd::index<runir::kr::features::Feature<FeatureTag>>>(&reference);
    if (!feature)
        return std::nullopt;
    if constexpr (std::same_as<FeatureTag, runir::kr::features::RelationTag>)
    {
        const auto arity = std::same_as<Category, runir::kr::description_logic::ConceptTag> ? std::size_t { 1 } : std::size_t { 2 };
        if (runir::kr::features::arity(context.references()->repository->view(*feature)) != arity)
            return std::nullopt;
    }
    return bind_feature_input<Category>(*feature, context).index();
}

/// A feature named `symbol` (empty: anonymous): `feature` where it has that name, else a feature of that name over its
/// concrete feature (a feature defined as another is that one).
template<runir::kr::features::FeatureTag FeatureTag>
urd::index_view<runir::kr::features::Feature<FeatureTag>, runir::kr::features::Repository>
named_feature(urd::index<runir::kr::features::Feature<FeatureTag>> feature, std::string_view symbol, runir::kr::features::Repository& repository, runir::kr::features::Builder& builder)
{
    const auto view = repository.view(feature);
    if (std::string_view(view.symbol()) == symbol)
        return view;
    auto feature_data = runir::kr::features::checkout<runir::kr::features::Feature<FeatureTag>>(builder);
    feature_data->symbol = symbol;
    std::visit([&](auto concrete) { urd::assign(feature_data->variant, concrete); }, view.variant());
    return repository.insert(*feature_data, builder).first;
}

/// The feature over a DL expression (a constructor of the module's repository), named `symbol` (empty:
/// anonymous): where the expression is only an input, the feature it is bound to (a feature defined as another is that
/// one), else a DL feature.
template<runir::kr::features::FeatureTag FeatureTag, typename Expression>
urd::index_view<runir::kr::features::Feature<FeatureTag>, runir::kr::features::Repository>
intern_feature(urd::index<Expression> expression, std::string_view symbol, runir::kr::features::Repository& repository, runir::kr::features::Builder& builder)
{
    const auto view = repository.view(expression);
    auto bound = std::optional<urd::index<runir::kr::features::Feature<FeatureTag>>> {};
    if constexpr (requires { view.variant(); })
        std::visit(
            [&]<typename Concrete>(Concrete concrete)
            {
                if constexpr (requires { concrete.input(); })
                    bound = concrete.input().feature().index();
            },
            view.variant());
    if (bound)
        return named_feature(*bound, symbol, repository, builder);
    auto feature_data = runir::kr::features::checkout<runir::kr::features::Feature<FeatureTag>>(builder);
    feature_data->symbol = symbol;
    auto concrete_data = runir::kr::features::checkout<runir::kr::description_logic::adaptors::ConcreteFeature<FeatureTag>>(builder);
    urd::assign(concrete_data->feature, view);
    urd::assign(feature_data->variant, repository.insert(*concrete_data, builder).first);
    return repository.insert(*feature_data, builder).first;
}

/// The relational feature of Category over a query of the module's expression repository, named `symbol` (empty:
/// anonymous).
template<runir::kr::relational::adaptors::QueryCategory Category>
urd::index_view<runir::kr::features::Feature<Category>, runir::kr::features::Repository> intern_relational_feature(runir::kr::relational::expression::QueryView<> query,
                                                                                                                 std::string_view symbol,
                                                                                                                 runir::kr::features::Repository& repository,
                                                                                                                 runir::kr::features::Builder& builder)
{
    auto concrete_data = runir::kr::features::checkout<runir::kr::relational::adaptors::ConcreteFeature<Category>>(builder);
    urd::assign(concrete_data->query, query);
    auto feature_data = runir::kr::features::checkout<runir::kr::features::Feature<Category>>(builder);
    feature_data->symbol = symbol;
    urd::assign(feature_data->variant, repository.insert(*concrete_data, builder).first);
    return repository.insert(*feature_data, builder).first;
}

/// Where a query is parsed: the module's expression repository, a builder for it, and the DL context its leaves'
/// operands (features, DL expressions) are parsed in.
class QueryContext
{
    runir::kr::relational::expression::Repository* m_repository;
    runir::kr::relational::expression::Builder* m_builder;
    const ConstructorContext* m_context;

public:
    using Repository = runir::kr::relational::expression::Repository;

    QueryContext(runir::kr::relational::expression::Repository& repository,
                 runir::kr::relational::expression::Builder& builder,
                 const ConstructorContext& context) noexcept :
        m_repository(&repository),
        m_builder(&builder),
        m_context(&context)
    {
    }

    [[nodiscard]] runir::kr::relational::expression::Repository& repository() const noexcept { return *m_repository; }

    [[nodiscard]] runir::kr::relational::expression::Builder& builder() const noexcept { return *m_builder; }

    [[nodiscard]] const ygg::diagnostics::DiagnosticContext& diagnostics() const noexcept { return m_context->diagnostics(); }

    [[nodiscard]] const ConstructorContext& constructor_context() const noexcept { return *m_context; }
};

/// The relation feature a DL choice of Category names or is: a named feature (a relation feature of its arity, or a
/// named DL feature's), or an anonymous one over its DL expression.
template<runir::kr::description_logic::ConceptOrRoleTag Category>
urd::index<runir::kr::features::Feature<runir::kr::features::RelationTag>> relation_operand(const runir::kr::description_logic::grammar::ast::ConstructorOrNonTerminal<Category>& node,
                                                                                         tyr::formalism::DomainView domain,
                                                                                         const ConstructorContext& context)
{
    using OperandFeature = runir::kr::features::Feature<runir::kr::features::RelationTag>;
    auto& repository = *context.references()->repository;
    auto& builder = *context.references()->builder;
    if (const auto* name = boost::get<runir::kr::description_logic::grammar::ast::FeatureName>(&node.get()))
        return std::visit(
            [&]<typename T>(urd::index<T> index) -> urd::index<OperandFeature>
            {
                if constexpr (std::same_as<T, OperandFeature>)
                    return index;
                else if constexpr (std::same_as<T, runir::kr::description_logic::Constructor<runir::kr::description_logic::ConceptTag>>
                                   || std::same_as<T, runir::kr::description_logic::Constructor<runir::kr::description_logic::RoleTag>>)
                    return intern_feature<runir::kr::features::RelationTag>(index, "", repository, builder).index();
                else
                    context.diagnostics().throw_at(name->name,
                                                   runir::kr::InvalidExpressionError("Feature `" + name->name.text + "` is not a relation feature."));
            },
            resolve_feature(name->name, context));
    return intern_feature<runir::kr::features::RelationTag>(parse(node, domain, context).index(), "", repository, builder).index();
}

/// A query of a module's or a classifier's features, in the module's expression repository.
inline runir::kr::relational::expression::QueryView<>
parse_query(const runir::kr::description_logic::grammar::ast::Query& node, tyr::formalism::DomainView domain, const ConstructorContext& context)
{
    const auto& references = require_module(node, "Queries", context);
    auto builder = runir::kr::relational::expression::Builder {};
    return parse(node, domain, QueryContext(references.repository->get<runir::kr::relational::expression::Repository>(), builder, context));
}

/// q_concept and q_role: an input of the query, bound to a relation feature of the arity of its columns.
template<typename Tag, typename Node>
auto parse_relation_input(const Node& node, tyr::formalism::DomainView domain, const QueryContext& context)
{
    const auto feature = relation_operand(node.operand, domain, context.constructor_context());
    const auto arity = runir::kr::features::arity(context.constructor_context().references()->repository->view(feature));
    if (arity != node.columns.size())
        context.diagnostics().throw_at(node,
                                       runir::kr::InvalidExpressionError(std::string(Tag::keyword) + " reads a relation of arity " + std::to_string(arity)
                                                                         + " into " + std::to_string(node.columns.size()) + " columns."));
    auto data = constructors::checkout<runir::kr::relational::expression::Query<Tag>>(context);
    data->feature = runir::kr::relational::expression::InputIdentifier<Tag>(feature.value);
    data->columns = constructors::parse_columns(node.columns, context);
    return constructors::intern_query(context, intern(context, *data).index());
}

inline auto parse(const runir::kr::description_logic::grammar::ast::QueryConcept& node, tyr::formalism::DomainView domain, const QueryContext& context)
{ return parse_relation_input<runir::kr::relational::expression::QueryConceptTag>(node, domain, context); }

inline auto parse(const runir::kr::description_logic::grammar::ast::QueryRole& node, tyr::formalism::DomainView domain, const QueryContext& context)
{ return parse_relation_input<runir::kr::relational::expression::QueryRoleTag>(node, domain, context); }

/// c_project and r_project: a DL input bound to a relational feature over the projection of the query to its columns.
template<runir::kr::description_logic::ConceptOrRoleTag Category>
auto parse(const runir::kr::description_logic::grammar::ast::Constructor<Category, runir::kr::relational::expression::ProjectTag>& node,
           tyr::formalism::DomainView domain,
           const ConstructorContext& context)
{
    if (!context.references() || !context.references()->repository)
        constructors::throw_projection_outside_module(node, context);
    // The projection, located where the c_project or r_project is.
    auto projection = runir::kr::description_logic::grammar::ast::QueryProject {};
    static_cast<boost::spirit::x3::position_tagged&>(projection) = node;
    projection.columns = node.columns;
    projection.operand = node.operand;
    auto query_node = runir::kr::description_logic::grammar::ast::Query(std::move(projection));
    static_cast<boost::spirit::x3::position_tagged&>(query_node) = node;
    try
    {
        const auto query = parse_query(query_node, domain, context);
        const auto& references = *context.references();
        return bind_feature_input<Category>(
            intern_relational_feature<runir::kr::features::RelationTag>(query, "", *references.repository, *references.builder).index(),
            context);
    }
    catch (const std::logic_error& error)
    {
        context.diagnostics().throw_at(node, runir::kr::InvalidExpressionError(error.what()));
    }
}

/// The relation feature a measure reads: a relation feature named by its operand (a Datalog head's, of any arity, or a
/// named DL feature's), an anonymous one over its DL expression, or an anonymous relational feature over its query.
inline urd::index<runir::kr::features::Feature<runir::kr::features::RelationTag>>
parse_measure_operand(const runir::kr::description_logic::grammar::ast::ConstructorOrNonTerminalVariant& node,
                      tyr::formalism::DomainView domain,
                      const ConstructorContext& context)
{
    auto& repository = *context.references()->repository;
    auto& builder = *context.references()->builder;
    return boost::apply_visitor(
        [&](const auto& value) -> urd::index<runir::kr::features::Feature<runir::kr::features::RelationTag>>
        {
            const auto& operand = unwrap(value);
            if constexpr (std::same_as<std::remove_cvref_t<decltype(operand)>, runir::kr::description_logic::grammar::ast::Query>)
                return intern_relational_feature<runir::kr::features::RelationTag>(parse_query(operand, domain, context), "", repository, builder).index();
            else
                return relation_operand(operand, domain, context);
        },
        node.get());
}

/// The module's (or classifier's) references, which features over Boolean and numerical expressions need: their
/// repository holds the features.
template<typename Node>
const ModuleReferences& require_features(const Node& node, const char* keyword, const ConstructorContext& context)
{
    const auto* references = context.references();
    if (!references || !references->repository)
        context.diagnostics().throw_at(node,
                                       runir::kr::InvalidExpressionError(std::string(keyword)
                                                                         + " is not a DL constructor: it is supported only in a module's or a classifier's features."));
    return *references;
}

/// The anonymous feature of a concrete feature of Category.
template<typename Category, typename Concrete>
urd::index<runir::kr::features::Feature<Category>> intern_concrete_feature(urd::index_view<Concrete, runir::kr::features::Repository> concrete,
                                                                            const ModuleReferences& references)
{
    auto feature_data = runir::kr::features::checkout<runir::kr::features::Feature<Category>>(*references.builder);
    urd::assign(feature_data->variant, concrete);
    return references.repository->insert(*feature_data, *references.builder).first.index();
}

/// A record of a language repository (nested in the features repository), built by `fill` (its builder's members).
template<typename Repository, typename Builder, typename Record, typename Fill>
urd::index_view<Record, Repository> intern_record(const ModuleReferences& references, Fill&& fill)
{
    // ponytail: a builder per record, parsing is not hot; one per parse if it shows.
    auto builder = Builder {};
    auto data = ygg::formalism::checkout<Record>(builder);
    fill(*data);
    return references.repository->template get<Repository>().insert(*data, builder).first;
}

/// A record of Types, viewed in Repository: one of a language's expressions.
template<typename Types, typename Repository>
using ExpressionView = boost::mp11::mp_rename<boost::mp11::mp_transform_q<boost::mp11::mp_bind_back<urd::index_view, Repository>, Types>, std::variant>;

/// A proposition (propositional repository) and a term (arithmetic repository), as parsed.
using Proposition = ExpressionView<runir::kr::propositional::ExpressionTypes, runir::kr::propositional::Repository>;
using Term = ExpressionView<runir::kr::arithmetic::NumericalExpressionTypes, runir::kr::arithmetic::Repository>;

/// The surface tag of a Boolean or numerical AST node.
template<typename Node>
struct syntax_tag_of;

template<typename Category, typename Tag>
struct syntax_tag_of<runir::kr::description_logic::grammar::ast::Constructor<Category, Tag>>
{
    using type = Tag;
};

/// The surface tags of the propositional constructors, and of the arithmetic terms.
using PropositionalSyntaxTags = boost::mp11::mp_append<boost::mp11::mp_list<runir::kr::propositional::AtomicStateSyntaxTag,
                                                                            runir::kr::propositional::AtomicGoalSyntaxTag,
                                                                            runir::kr::propositional::BooleanConstantTag,
                                                                            runir::kr::propositional::NotTag>,
                                                       runir::kr::description_logic::grammar::ast::LogicalSyntaxTags,
                                                       runir::kr::description_logic::grammar::ast::BooleanComparisonSyntaxTags>;
using TermSyntaxTags = boost::mp11::mp_append<boost::mp11::mp_list<runir::kr::arithmetic::NumericalConstantTag>,
                                              runir::kr::description_logic::grammar::ast::ArithmeticSyntaxTags>;

/// Whether an AST node is a propositional constructor; an arithmetic term.
template<typename Node>
concept PropositionalNode = boost::mp11::mp_contains<PropositionalSyntaxTags, typename syntax_tag_of<Node>::type>::value;

template<typename Node>
concept TermNode = boost::mp11::mp_contains<TermSyntaxTags, typename syntax_tag_of<Node>::type>::value;

template<runir::kr::description_logic::BooleanOrNumericalTag Category>
urd::index<runir::kr::features::Feature<Category>>
parse_feature(const runir::kr::description_logic::grammar::ast::ConstructorOrNonTerminal<Category>& node, tyr::formalism::DomainView domain, const ConstructorContext& context);

template<runir::kr::description_logic::BooleanOrNumericalTag Category>
urd::index<runir::kr::features::Feature<Category>>
parse_feature(const runir::kr::description_logic::grammar::ast::Constructor<Category>& node, tyr::formalism::DomainView domain, const ConstructorContext& context);

Proposition parse_proposition(const runir::kr::description_logic::grammar::ast::BooleanChoice& node, tyr::formalism::DomainView domain, const ConstructorContext& context);

Term parse_term(const runir::kr::description_logic::grammar::ast::NumericalChoice& node, tyr::formalism::DomainView domain, const ConstructorContext& context);

/// A measure (b_nonempty, n_count): a measure feature over its operand.
template<runir::kr::measures::adaptors::MeasureCategory Category, typename Node>
urd::index<runir::kr::features::Feature<Category>> parse_measure(const Node& node, tyr::formalism::DomainView domain, const ConstructorContext& context)
{
    const auto& references = require_features(node, runir::kr::measures::adaptors::MeasureTagOf<Category>::keyword, context);
    auto& repository = *references.repository;
    auto& builder = *references.builder;
    const auto operand = parse_measure_operand(node.operand, domain, context);
    const auto measure = intern_record<runir::kr::measures::Repository, runir::kr::measures::Builder, runir::kr::measures::Measure<runir::kr::measures::adaptors::MeasureTagOf<Category>>>(
        references,
        [&](auto& data) { data.operand = runir::kr::features::InputIdentifier<runir::kr::features::RelationTag>(operand.value); });
    auto data = runir::kr::features::checkout<runir::kr::measures::adaptors::ConcreteFeature<Category>>(builder);
    urd::assign(data->expression, measure);
    return intern_concrete_feature<Category>(repository.insert(*data, builder).first, references);
}

/// b_atomic_state and b_atomic_goal: a propositional atom.
template<typename Node>
    requires(std::same_as<Node, runir::kr::description_logic::grammar::ast::BooleanAtomicState>
             || std::same_as<Node, runir::kr::description_logic::grammar::ast::BooleanAtomicGoal>)
Proposition parse_proposition_node(const Node& node, tyr::formalism::DomainView domain, const ConstructorContext& context)
{
    constexpr auto is_state = std::same_as<Node, runir::kr::description_logic::grammar::ast::BooleanAtomicState>;
    constexpr auto keyword = is_state ? runir::kr::propositional::AtomicStateSyntaxTag::keyword : runir::kr::propositional::AtomicGoalSyntaxTag::keyword;
    const auto& references = require_features(node, keyword, context);
    return runir::kr::parser::resolve_predicate(
        domain,
        node.predicate_name,
        0,
        keyword,
        context.diagnostics(),
        [&]<typename T>(T, auto predicate) -> Proposition
        {
            using AtomicTag = std::conditional_t<is_state, runir::kr::description_logic::AtomicStateTag<T>, runir::kr::description_logic::AtomicGoalTag<T>>;
            return intern_record<runir::kr::propositional::Repository, runir::kr::propositional::Builder, runir::kr::propositional::Atom<AtomicTag>>(
                references,
                [&](auto& data)
                {
                    constructors::take(data.predicate, std::move(predicate));
                    data.polarity = node.polarity;
                });
        });
}

inline Proposition
parse_proposition_node(const runir::kr::description_logic::grammar::ast::BooleanConstant& node, tyr::formalism::DomainView, const ConstructorContext& context)
{
    const auto& references = require_features(node, runir::kr::propositional::BooleanConstantTag::keyword, context);
    return intern_record<runir::kr::propositional::Repository, runir::kr::propositional::Builder, runir::kr::propositional::Constant>(
        references,
        [&](auto& data) { data.value = node.value; });
}

inline Proposition parse_proposition_node(const runir::kr::description_logic::grammar::ast::BooleanNot& node, tyr::formalism::DomainView domain, const ConstructorContext& context)
{
    const auto& references = require_features(node, runir::kr::propositional::NotTag::keyword, context);
    const auto operand = parse_proposition(node.operand, domain, context);
    return intern_record<runir::kr::propositional::Repository, runir::kr::propositional::Builder, runir::kr::propositional::Not>(
        references,
        [&](auto& data) { urd::assign(data.operand, operand); });
}

/// A binary operator Record of a language repository over two operands parsed by `parse_operand`, its operation the
/// surface tag's.
template<typename Repository, typename Builder, typename Record, typename Tag, typename Node, typename ParseOperand>
urd::index_view<Record, Repository> parse_binary(const Node& node, const ConstructorContext& context, ParseOperand&& parse_operand)
{
    const auto& references = require_features(node, Tag::keyword, context);
    const auto left = parse_operand(node.left_operand);
    const auto right = parse_operand(node.right_operand);
    return intern_record<Repository, Builder, Record>(references,
                                                      [&](auto& data)
                                                      {
                                                          data.operation = Tag::operation;
                                                          urd::assign(data.left_operand, left);
                                                          urd::assign(data.right_operand, right);
                                                      });
}

/// b_and, b_or: a connective.
template<runir::kr::description_logic::grammar::ast::LogicalSyntaxTag Tag>
Proposition parse_proposition_node(const runir::kr::description_logic::grammar::ast::Constructor<runir::kr::description_logic::BooleanTag, Tag>& node,
                                   tyr::formalism::DomainView domain,
                                   const ConstructorContext& context)
{
    return parse_binary<runir::kr::propositional::Repository,
                        runir::kr::propositional::Builder,
                        runir::kr::propositional::BinaryOperator<runir::kr::propositional::LogicalOperatorKind>,
                        Tag>(node, context, [&](const auto& operand) { return parse_proposition(operand, domain, context); });
}

/// b_eq, b_neq: a comparison of truth values.
template<runir::kr::description_logic::grammar::ast::ComparisonSyntaxTag<runir::kr::description_logic::BooleanTag> Tag>
Proposition parse_proposition_node(const runir::kr::description_logic::grammar::ast::Constructor<runir::kr::description_logic::BooleanTag, Tag>& node,
                                   tyr::formalism::DomainView domain,
                                   const ConstructorContext& context)
{
    return parse_binary<runir::kr::propositional::Repository,
                        runir::kr::propositional::Builder,
                        runir::kr::propositional::BinaryOperator<runir::kr::propositional::ComparisonOperatorKind>,
                        Tag>(node, context, [&](const auto& operand) { return parse_proposition(operand, domain, context); });
}

inline Term parse_term_node(const runir::kr::description_logic::grammar::ast::NumericalConstant& node, tyr::formalism::DomainView, const ConstructorContext& context)
{
    const auto& references = require_features(node, runir::kr::arithmetic::NumericalConstantTag::keyword, context);
    return intern_record<runir::kr::arithmetic::Repository, runir::kr::arithmetic::Builder, runir::kr::arithmetic::Constant>(
        references,
        [&](auto& data) { data.value = node.value; });
}

/// n_add .. n_max: an arithmetic operation.
template<runir::kr::description_logic::grammar::ast::ArithmeticSyntaxTag Tag>
Term parse_term_node(const runir::kr::description_logic::grammar::ast::Constructor<runir::kr::description_logic::NumericalTag, Tag>& node,
                     tyr::formalism::DomainView domain,
                     const ConstructorContext& context)
{
    return parse_binary<runir::kr::arithmetic::Repository,
                        runir::kr::arithmetic::Builder,
                        runir::kr::arithmetic::BinaryOperator<runir::kr::arithmetic::ArithmeticOperatorKind>,
                        Tag>(node, context, [&](const auto& operand) { return parse_term(operand, domain, context); });
}

/// n_eq .. n_ge: an arithmetic atom, a comparison of two terms.
template<runir::kr::description_logic::grammar::ast::ComparisonSyntaxTag<runir::kr::description_logic::NumericalTag> Tag>
urd::index_view<runir::kr::arithmetic::BinaryOperator<runir::kr::propositional::ComparisonOperatorKind>, runir::kr::arithmetic::Repository>
parse_arithmetic_atom(const runir::kr::description_logic::grammar::ast::Constructor<runir::kr::description_logic::BooleanTag, Tag>& node,
                      tyr::formalism::DomainView domain,
                      const ConstructorContext& context)
{
    return parse_binary<runir::kr::arithmetic::Repository,
                        runir::kr::arithmetic::Builder,
                        runir::kr::arithmetic::BinaryOperator<runir::kr::propositional::ComparisonOperatorKind>,
                        Tag>(node, context, [&](const auto& operand) { return parse_term(operand, domain, context); });
}

/**
 * The features of Boolean and numerical constructors, per language: a propositional constructor's, an arithmetic
 * term's or atom's, a measure's, an argument's.
 */

template<PropositionalNode Node>
urd::index<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>>
feature_of_node(const Node& node, tyr::formalism::DomainView domain, const ConstructorContext& context)
{
    const auto expression = parse_proposition_node(node, domain, context);
    const auto& references = *context.references();
    auto data = runir::kr::features::checkout<runir::kr::propositional::adaptors::ConcreteFeature<runir::kr::description_logic::BooleanTag>>(*references.builder);
    urd::assign(data->expression, expression);
    return intern_concrete_feature<runir::kr::description_logic::BooleanTag>(references.repository->insert(*data, *references.builder).first, references);
}

template<TermNode Node>
urd::index<runir::kr::features::Feature<runir::kr::description_logic::NumericalTag>>
feature_of_node(const Node& node, tyr::formalism::DomainView domain, const ConstructorContext& context)
{
    const auto expression = parse_term_node(node, domain, context);
    const auto& references = *context.references();
    auto data = runir::kr::features::checkout<runir::kr::arithmetic::adaptors::ConcreteFeature<runir::kr::description_logic::NumericalTag>>(*references.builder);
    urd::assign(data->expression, expression);
    return intern_concrete_feature<runir::kr::description_logic::NumericalTag>(references.repository->insert(*data, *references.builder).first, references);
}

template<runir::kr::description_logic::grammar::ast::ComparisonSyntaxTag<runir::kr::description_logic::NumericalTag> Tag>
urd::index<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>>
feature_of_node(const runir::kr::description_logic::grammar::ast::Constructor<runir::kr::description_logic::BooleanTag, Tag>& node,
                tyr::formalism::DomainView domain,
                const ConstructorContext& context)
{
    const auto expression = parse_arithmetic_atom(node, domain, context);
    const auto& references = *context.references();
    auto data = runir::kr::features::checkout<runir::kr::arithmetic::adaptors::ConcreteFeature<runir::kr::description_logic::BooleanTag>>(*references.builder);
    urd::assign(data->expression, expression);
    return intern_concrete_feature<runir::kr::description_logic::BooleanTag>(references.repository->insert(*data, *references.builder).first, references);
}

inline urd::index<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>>
feature_of_node(const runir::kr::description_logic::grammar::ast::BooleanNonempty& node, tyr::formalism::DomainView domain, const ConstructorContext& context)
{ return parse_measure<runir::kr::description_logic::BooleanTag>(node, domain, context); }

inline urd::index<runir::kr::features::Feature<runir::kr::description_logic::NumericalTag>>
feature_of_node(const runir::kr::description_logic::grammar::ast::NumericalCount& node, tyr::formalism::DomainView domain, const ConstructorContext& context)
{ return parse_measure<runir::kr::description_logic::NumericalTag>(node, domain, context); }

inline urd::index<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>>
feature_of_node(const runir::kr::description_logic::grammar::ast::BooleanArgument& node, tyr::formalism::DomainView, const ConstructorContext& context)
{
    require_arguments(node, context);
    const auto& references = require_module(node, "Arguments", context);
    return intern_indexical_feature<runir::kr::description_logic::BooleanTag>(resolve_reference(node.argument, references.boolean_arguments, "boolean argument", context),
                                                                              references);
}

inline urd::index<runir::kr::features::Feature<runir::kr::description_logic::NumericalTag>>
feature_of_node(const runir::kr::description_logic::grammar::ast::NumericalArgument& node, tyr::formalism::DomainView, const ConstructorContext& context)
{
    require_arguments(node, context);
    const auto& references = require_module(node, "Arguments", context);
    return intern_indexical_feature<runir::kr::description_logic::NumericalTag>(
        resolve_reference(node.argument, references.numerical_arguments, "numerical argument", context),
        references);
}

/// The feature a Boolean or numerical choice names (a named feature of Category); a nonterminal throws.
template<runir::kr::description_logic::BooleanOrNumericalTag Category, typename Value>
urd::index<runir::kr::features::Feature<Category>> named_feature_of(const Value& unwrapped, const ConstructorContext& context)
{
    if constexpr (std::same_as<Value, runir::kr::description_logic::grammar::ast::NonTerminal<Category>>)
        context.diagnostics().throw_at(unwrapped.name,
                                       runir::kr::InvalidExpressionError(std::string(context.capabilities().language) + " cannot reference grammar nonterminals."));
    else
    {
        const auto feature = resolve_feature(unwrapped.name, context);
        if (const auto* index = std::get_if<urd::index<runir::kr::features::Feature<Category>>>(&feature))
            return *index;
        context.diagnostics().throw_at(unwrapped.name,
                                       runir::kr::InvalidExpressionError("Feature `" + unwrapped.name.text + "` is not a " + Category::name + " feature."));
    }
}

/// A Boolean input of a proposition, and a numerical input of a term: bound to `feature`.
inline Proposition proposition_input(urd::index<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>> feature, const ConstructorContext& context)
{
    return intern_record<runir::kr::propositional::Repository, runir::kr::propositional::Builder, runir::kr::propositional::Input>(
        *context.references(),
        [&](auto& data) { data.feature = runir::kr::features::InputIdentifier<runir::kr::description_logic::BooleanTag>(feature.value); });
}

inline Term term_input(urd::index<runir::kr::features::Feature<runir::kr::description_logic::NumericalTag>> feature, const ConstructorContext& context)
{
    return intern_record<runir::kr::arithmetic::Repository, runir::kr::arithmetic::Builder, runir::kr::arithmetic::Input>(
        *context.references(),
        [&](auto& data) { data.feature = runir::kr::features::InputIdentifier<runir::kr::description_logic::NumericalTag>(feature.value); });
}

/// A proposition: a propositional constructor as it is, anything else (a feature name, another language's constructor)
/// an input bound to its feature.
inline Proposition parse_proposition(const runir::kr::description_logic::grammar::ast::BooleanChoice& node, tyr::formalism::DomainView domain, const ConstructorContext& context)
{
    return boost::apply_visitor(
        [&]<typename Value>(const Value& value) -> Proposition
        {
            const auto& unwrapped = unwrap(value);
            if constexpr (std::same_as<Unwrapped<Value>, runir::kr::description_logic::grammar::ast::Constructor<runir::kr::description_logic::BooleanTag>>)
                return boost::apply_visitor(
                    [&]<typename Alternative>(const Alternative& alternative) -> Proposition
                    {
                        const auto& node_ = unwrap(alternative);
                        if constexpr (PropositionalNode<Unwrapped<Alternative>>)
                            return parse_proposition_node(node_, domain, context);
                        else
                            return proposition_input(feature_of_node(node_, domain, context), context);
                    },
                    unwrapped.get());
            else
                return proposition_input(named_feature_of<runir::kr::description_logic::BooleanTag>(unwrapped, context), context);
        },
        node.get());
}

/// A term: an arithmetic term as it is, anything else an input bound to its feature.
inline Term parse_term(const runir::kr::description_logic::grammar::ast::NumericalChoice& node, tyr::formalism::DomainView domain, const ConstructorContext& context)
{
    return boost::apply_visitor(
        [&]<typename Value>(const Value& value) -> Term
        {
            const auto& unwrapped = unwrap(value);
            if constexpr (std::same_as<Unwrapped<Value>, runir::kr::description_logic::grammar::ast::Constructor<runir::kr::description_logic::NumericalTag>>)
                return boost::apply_visitor(
                    [&]<typename Alternative>(const Alternative& alternative) -> Term
                    {
                        const auto& node_ = unwrap(alternative);
                        if constexpr (TermNode<Unwrapped<Alternative>>)
                            return parse_term_node(node_, domain, context);
                        else
                            return term_input(feature_of_node(node_, domain, context), context);
                    },
                    unwrapped.get());
            else
                return term_input(named_feature_of<runir::kr::description_logic::NumericalTag>(unwrapped, context), context);
        },
        node.get());
}

/// The feature over a Boolean or numerical expression: in the propositional, arithmetic, measure or indexical language.
template<runir::kr::description_logic::BooleanOrNumericalTag Category>
urd::index<runir::kr::features::Feature<Category>>
parse_feature(const runir::kr::description_logic::grammar::ast::Constructor<Category>& node, tyr::formalism::DomainView domain, const ConstructorContext& context)
{ return boost::apply_visitor([&](const auto& alternative) { return feature_of_node(unwrap(alternative), domain, context); }, node.get()); }

/// The feature a Boolean or numerical choice names or is.
template<runir::kr::description_logic::BooleanOrNumericalTag Category>
urd::index<runir::kr::features::Feature<Category>>
parse_feature(const runir::kr::description_logic::grammar::ast::ConstructorOrNonTerminal<Category>& node, tyr::formalism::DomainView domain, const ConstructorContext& context)
{
    return boost::apply_visitor(
        [&]<typename Value>(const Value& value) -> urd::index<runir::kr::features::Feature<Category>>
        {
            const auto& unwrapped = unwrap(value);
            if constexpr (std::same_as<Unwrapped<Value>, runir::kr::description_logic::grammar::ast::Constructor<Category>>)
                return parse_feature(unwrapped, domain, context);
            else
                return named_feature_of<Category>(unwrapped, context);
        },
        node.get());
}

inline auto parse(const runir::kr::description_logic::grammar::ast::ConceptRegister& node, tyr::formalism::DomainView, const ConstructorContext& context)
{
    require_registers(node, context);
    const auto& references = require_module(node, "Registers", context);
    return bind_input<runir::kr::description_logic::ConceptTag>(resolve_reference(node.slot, references.concept_registers, "concept register", context), references, context);
}

inline auto parse(const runir::kr::description_logic::grammar::ast::ConceptArgument& node, tyr::formalism::DomainView, const ConstructorContext& context)
{
    require_arguments(node, context);
    const auto& references = require_module(node, "Arguments", context);
    return bind_input<runir::kr::description_logic::ConceptTag>(resolve_reference(node.argument, references.concept_arguments, "concept argument", context),
                                                 references,
                                                 context);
}

inline auto parse(const runir::kr::description_logic::grammar::ast::RoleRegister& node, tyr::formalism::DomainView, const ConstructorContext& context)
{
    require_registers(node, context);
    const auto& references = require_module(node, "Registers", context);
    return bind_input<runir::kr::description_logic::RoleTag>(resolve_reference(node.slot, references.role_registers, "role register", context), references, context);
}

inline auto parse(const runir::kr::description_logic::grammar::ast::RoleArgument& node, tyr::formalism::DomainView, const ConstructorContext& context)
{
    require_arguments(node, context);
    const auto& references = require_module(node, "Arguments", context);
    return bind_input<runir::kr::description_logic::RoleTag>(resolve_reference(node.argument, references.role_arguments, "role argument", context), references, context);
}

}  // namespace runir::kr::parser::ext_constructors

#endif
