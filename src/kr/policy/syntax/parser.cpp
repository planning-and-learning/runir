// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/syntax/parser.hpp"

#include "kr/parser/datalog.hpp"
#include "kr/parser/ext_constructors.hpp"
#include "kr/parser/observations.hpp"
#include "kr/parser/resolution.hpp"
#include "runir/kr/description_logic/syntax/canonicalization.hpp"
#include "runir/kr/description_logic/syntax/grammar/ast/ast.hpp"
#include "runir/kr/description_logic/syntax/grammar/ast/ast_adapted.hpp"
#include "runir/kr/description_logic/syntax/grammar/parser.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/features/syntax/arity.hpp"
#include "runir/kr/errors.hpp"
#include <yggdrasil/diagnostics/x3.hpp>
#include "runir/kr/policy/syntax/canonicalization.hpp"
#include "runir/kr/policy/syntax/ast/ast_adapted.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/policy/syntax/xcondition_builder.hpp"
#include "runir/kr/policy/syntax/xeffect_builder.hpp"
#include "tyr/formalism/planning/environment_actions.hpp"

#include <algorithm>
#include <boost/fusion/include/for_each.hpp>
#include <boost/fusion/support/is_sequence.hpp>
#include <boost/spirit/home/x3/support/ast/variant.hpp>
#include <boost/variant/apply_visitor.hpp>
#include <memory>
#include <optional>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <tyr/formalism/repository.hpp>
#include <unordered_map>
#include <unordered_set>
#include <urd/elements/children.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/maps/std_map.hpp>
#include <urd/repr/sequences/segmented.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/values/dense_set.hpp>
#include <urd/repr/values/indexed.hpp>
#include <urd/repr/values/std_set.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>
#include <yggdrasil/core/config.hpp>

namespace runir::kr::policy
{
namespace
{
/// Collects the heads that head features name anywhere in a syntax tree.
struct HeadNames
{
    urd::Store<urd::set<std::string>, urd::sorted>* names;

    template<typename T>
    void operator()(const T& node) const
    {
        if constexpr (requires { node.head.text; })
            names->insert(node.head.text);
        else if constexpr (std::same_as<T, std::string>)
            return;
        else if constexpr (requires { node.get().which(); })
            boost::apply_visitor([this](const auto& alternative) { (*this)(alternative); }, node.get());
        else if constexpr (requires { node.get(); })
            (*this)(node.get());
        else if constexpr (requires {
                               node.has_value();
                               *node;
                           })
        {
            if (node)
                (*this)(*node);
        }
        else if constexpr (std::ranges::range<T>)
        {
            for (const auto& element : node)
                (*this)(element);
        }
        else if constexpr (boost::fusion::traits::is_sequence<T>::value)
            boost::fusion::for_each(node, *this);
    }
};

using runir::kr::parser::ext_constructors::ConstructorContext;
using runir::kr::parser::ext_constructors::ModuleReferences;
using runir::kr::parser::ext_constructors::parse;

struct ParserBuilders
{
    runir::kr::description_logic::Builder* dl;
    runir::kr::policy::Builder* policy;
    runir::kr::indexicals::Builder* indexicals;
    runir::kr::features::Builder* features;
};

using runir::kr::parser::constructors::intern;
using runir::kr::parser::constructors::parse;
using runir::kr::parser::constructors::parse_constructor;

/// A feature that reads a head of the module's :datalog section, interned under its symbol: a set of object tuples of
/// the head's arity, a Boolean over a nullary head, or a numerical over a unary one (its least value).
template<runir::kr::features::FeatureTag Category>
runir::kr::parser::datalog::FeatureReference
parse_head_feature(const ast::HeadFeature<Category>& feature, const ast::Identifier& symbol, const ConstructorContext& context)
{
    using FeatureTag = Category;
    const auto head = context.references()->datalog->head(feature.head);
    if (!head)
        context.diagnostics().throw_at(feature.head, runir::kr::UndefinedSymbolError("Datalog head", feature.head.text));
    auto& repository = *context.references()->repository;
    auto& builder = *context.references()->builder;
    auto concrete = runir::kr::policy::checkout<runir::kr::datalog::adaptors::ConcreteFeature<FeatureTag>>(builder);
    urd::assign(concrete->program, repository.view(head->program));
    concrete->relation = head->relation.value;
    const auto arity = repository.view(head->relation).arity();
    if constexpr (!std::same_as<FeatureTag, runir::kr::features::RelationTag>)
    {
        const auto expected = std::same_as<FeatureTag, runir::kr::description_logic::BooleanTag> ? std::size_t { 0 } : std::size_t { 1 };
        if (arity != expected)
            context.diagnostics().throw_at(feature.head,
                                           runir::kr::InvalidExpressionError("Datalog head " + feature.head.text + ": a " + FeatureTag::keyword
                                                                             + " feature reads a head of arity " + std::to_string(expected) + ", not "
                                                                             + std::to_string(arity) + "."));
    }
    auto data = runir::kr::policy::checkout<runir::kr::features::Feature<FeatureTag>>(builder);
    urd::assign(data->variant, repository.insert(*concrete, builder).first);
    data->symbol = symbol.text;
    return repository.insert(*data, builder).first.index();
}

template<typename T>
auto intern(Repository& repository, runir::kr::policy::Builder& builder, urd::builder<T, Repository>& built)
{ return repository.insert(built, builder).first; }

template<typename T>
struct AstCategory
{
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct AstCategory<ast::Argument<Category>>
{
    using Type = Category;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct AstCategory<ast::Register<Category>>
{
    using Type = Category;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct AstCategory<ast::Feature<Category>>
{
    using Type = Category;
};

template<runir::kr::features::FeatureTag Category>
struct AstCategory<ast::HeadFeature<Category>>
{
    using Type = Category;
};

template<>
struct AstCategory<ast::QueryFeature>
{
    using Type = runir::kr::features::RelationTag;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct AstCategory<ast::LoadRule<Category>>
{
    using Type = Category;
    using Kind = LoadTag<Category>;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct AstCategory<ast::ChooseRule<Category>>
{
    using Type = Category;
    using Kind = ChooseTag<Category>;
};

template<typename T>
using AstCategoryT = typename AstCategory<std::remove_cvref_t<T>>::Type;

template<runir::kr::description_logic::ValueCategoryTag Category>
auto intern_argument(Repository& repository, runir::kr::indexicals::Builder& builder, const ast::Argument<Category>& argument, ygg::uint_t identifier)
{
    auto data = runir::kr::indexicals::checkout<runir::kr::indexicals::Argument<Category>>(builder);
    data->name = argument.symbol.text;
    data->identifier = runir::kr::description_logic::ArgumentIdentifier<Category>(identifier);
    return repository.get<runir::kr::features::Repository>().get<runir::kr::indexicals::Repository>().insert(*data, builder).first;
}

struct SignatureCounts
{
    std::size_t concepts = 0;
    std::size_t roles = 0;
    std::size_t booleans = 0;
    std::size_t numericals = 0;

    bool operator==(const SignatureCounts&) const noexcept = default;
};

std::string signature_text(const SignatureCounts& counts)
{
    return "concept=" + std::to_string(counts.concepts) + ", role=" + std::to_string(counts.roles) + ", boolean=" + std::to_string(counts.booleans)
           + ", numerical=" + std::to_string(counts.numericals);
}

template<runir::kr::description_logic::ValueCategoryTag Category>
void increment(SignatureCounts& counts)
{
    if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
        ++counts.concepts;
    else if constexpr (std::same_as<Category, runir::kr::description_logic::RoleTag>)
        ++counts.roles;
    else if constexpr (std::same_as<Category, runir::kr::description_logic::BooleanTag>)
        ++counts.booleans;
    else if constexpr (std::same_as<Category, runir::kr::description_logic::NumericalTag>)
        ++counts.numericals;
}

/// Per module name, the counts of its arguments by category: a call to it passes as many.
using Signatures = urd::Store<urd::map<std::string, SignatureCounts>, urd::stable_refs>;

SignatureCounts signature_counts(const ast::Module& module_)
{
    auto result = SignatureCounts {};
    for (const auto& argument : module_.arguments)
        boost::apply_visitor([&]<typename Concrete>(const Concrete&) { increment<AstCategoryT<Concrete>>(result); }, argument.get());
    return result;
}

template<runir::kr::description_logic::ValueCategoryTag Category>
void validate_unique_names(const urd::Store<urd::sequence<ast::Register<Category>>>& declarations,
                           const char* kind,
                           const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    auto names = urd::Store<urd::set<std::string>, urd::stable_refs> {};
    for (const auto& declaration : declarations)
        if (!names.emplace(declaration.symbol.text).second)
            diagnostics.throw_at(declaration.symbol, runir::kr::DuplicateDefinitionError(std::string(kind) + " register", declaration.symbol.text));
}

template<runir::kr::description_logic::ValueCategoryTag Category>
urd::Store<urd::sequence<ast::Register<Category>>> collect_registers(const urd::Store<urd::sequence<ast::RegisterVariant>>& registers)
{
    auto result = urd::Store<urd::sequence<ast::Register<Category>>> {};
    for (const auto& reg : registers)
    {
        boost::apply_visitor(
            [&]<typename Concrete>(const Concrete& concrete)
            {
                using ConcreteCategory = AstCategoryT<Concrete>;
                if constexpr (std::same_as<ConcreteCategory, Category>)
                    result.push_back(concrete);
            },
            reg.get());
    }
    return result;
}

void validate_module_declarations(const ast::Module& module_, const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    auto concept_arguments = urd::Store<urd::set<std::string>, urd::stable_refs> {};
    auto role_arguments = urd::Store<urd::set<std::string>, urd::stable_refs> {};
    auto boolean_arguments = urd::Store<urd::set<std::string>, urd::stable_refs> {};
    auto numerical_arguments = urd::Store<urd::set<std::string>, urd::stable_refs> {};

    const auto add_argument = [&](auto& names, const ast::Identifier& symbol, const char* kind)
    {
        if (!names.emplace(symbol.text).second)
            diagnostics.throw_at(symbol, runir::kr::DuplicateDefinitionError(std::string(kind) + " argument", symbol.text));
    };

    for (const auto& argument : module_.arguments)
    {
        boost::apply_visitor(
            [&]<typename Concrete>(const Concrete& concrete)
            {
                using Category = AstCategoryT<Concrete>;
                if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
                    add_argument(concept_arguments, concrete.symbol, "concept");
                else if constexpr (std::same_as<Category, runir::kr::description_logic::RoleTag>)
                    add_argument(role_arguments, concrete.symbol, "role");
                else if constexpr (std::same_as<Category, runir::kr::description_logic::BooleanTag>)
                    add_argument(boolean_arguments, concrete.symbol, "boolean");
                else if constexpr (std::same_as<Category, runir::kr::description_logic::NumericalTag>)
                    add_argument(numerical_arguments, concrete.symbol, "numerical");
            },
            argument.get());
    }

    validate_unique_names(collect_registers<runir::kr::description_logic::ConceptTag>(module_.registers), "concept", diagnostics);
    validate_unique_names(collect_registers<runir::kr::description_logic::RoleTag>(module_.registers), "role", diagnostics);

    auto feature_symbols = urd::Store<urd::set<std::string>, urd::stable_refs> {};
    for (const auto& feature : module_.features)
        boost::apply_visitor(
            [&](const auto& concrete)
            {
                if (!feature_symbols.emplace(concrete.symbol.text).second)
                    diagnostics.throw_at(concrete.symbol, runir::kr::DuplicateDefinitionError("feature", concrete.symbol.text));
            },
            feature.get());

    auto rule_symbols = urd::Store<urd::set<std::string>, urd::stable_refs> {};
    for (const auto& entry : module_.rule_entries)
    {
        if (!rule_symbols.emplace(entry.symbol.text).second)
            diagnostics.throw_at(entry.symbol, runir::kr::DuplicateDefinitionError("rule", entry.symbol.text));
        for (const auto& rule : entry.rules)
            boost::apply_visitor(
                [&]<typename Concrete>(const Concrete& concrete)
                {
                    if constexpr (std::same_as<Concrete, ast::BacktrackRule>)
                    {
                        if (entry.target)
                            diagnostics.throw_at(*entry.target, runir::kr::InvalidExpressionError("Backtrack rules must not declare a target memory state."));
                    }
                    else if (!entry.target)
                        diagnostics.throw_at(concrete, runir::kr::InvalidExpressionError("Transition rules require a target memory state."));
                },
                rule.get());
    }
}

void append_argument(Repository& repository,
                     runir::kr::indexicals::Builder& builder,
                     urd::builder<Module, Repository>& data,
                     ModuleReferences& references,
                     const ast::ArgumentVariant& argument,
                     ygg::uint_t& concept_identifier,
                     ygg::uint_t& role_identifier,
                     ygg::uint_t& boolean_identifier,
                     ygg::uint_t& numerical_identifier)
{
    boost::apply_visitor(
        [&]<typename Concrete>(const Concrete& concrete)
        {
            using Category = AstCategoryT<Concrete>;
            if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
            {
                const auto interned = intern_argument<Category>(repository, builder, concrete, concept_identifier++);
                const auto index = interned.index();
                urd::append(data.concept_arguments, interned);
                references.concept_arguments.by_name.emplace(concrete.symbol.text, index);
                references.concept_arguments.by_identifier.push_back(index);
            }
            else if constexpr (std::same_as<Category, runir::kr::description_logic::RoleTag>)
            {
                const auto interned = intern_argument<Category>(repository, builder, concrete, role_identifier++);
                const auto index = interned.index();
                urd::append(data.role_arguments, interned);
                references.role_arguments.by_name.emplace(concrete.symbol.text, index);
                references.role_arguments.by_identifier.push_back(index);
            }
            else if constexpr (std::same_as<Category, runir::kr::description_logic::BooleanTag>)
            {
                const auto interned = intern_argument<Category>(repository, builder, concrete, boolean_identifier++);
                const auto index = interned.index();
                urd::append(data.boolean_arguments, interned);
                references.boolean_arguments.by_name.emplace(concrete.symbol.text, index);
                references.boolean_arguments.by_identifier.push_back(index);
            }
            else if constexpr (std::same_as<Category, runir::kr::description_logic::NumericalTag>)
            {
                const auto interned = intern_argument<Category>(repository, builder, concrete, numerical_identifier++);
                const auto index = interned.index();
                urd::append(data.numerical_arguments, interned);
                references.numerical_arguments.by_name.emplace(concrete.symbol.text, index);
                references.numerical_arguments.by_identifier.push_back(index);
            }
        },
        argument.get());
}

template<runir::kr::features::FeatureTag FeatureTag>
using FeatureMap = urd::Store<urd::map<std::string, urd::index<runir::kr::features::Feature<FeatureTag>>>, urd::stable_refs>;

/// A module's named features, per category.
struct ModuleFeatures
{
    FeatureMap<runir::kr::features::RelationTag> relations;
    FeatureMap<runir::kr::description_logic::BooleanTag> booleans;
    FeatureMap<runir::kr::description_logic::NumericalTag> numericals;
};

/// Interns a named feature of the module: a concept or role expression as a DL concrete feature (an expression that is
/// only an input as the feature bound to it); a feature (a Datalog head's, or one over a Boolean or numerical
/// expression) under its symbol.
template<runir::kr::features::FeatureTag FeatureTag>
void append_feature(Repository& repository,
                    ParserBuilders& builders,
                    urd::builder<Module, Repository>& module_data,
                    const ast::Identifier& symbol,
                    const runir::kr::parser::datalog::FeatureReference& expression,
                    ModuleFeatures& features)
{
    std::visit(
        [&]<typename Expression>(urd::index<Expression> index)
        {
            constexpr auto is_description_logic = std::same_as<FeatureTag, runir::kr::features::RelationTag>
                                                  && boost::mp11::mp_contains<typename runir::kr::description_logic::adaptors::FeatureExpression<FeatureTag>::Types, Expression>::value;
            if constexpr (is_description_logic || std::same_as<Expression, runir::kr::features::Feature<FeatureTag>>)
            {
                const auto view = [&]
                {
                    if constexpr (is_description_logic)
                        return runir::kr::parser::ext_constructors::intern_feature<FeatureTag>(index, symbol.text, repository.get<runir::kr::features::Repository>(), *builders.features);
                    else
                        return runir::kr::parser::ext_constructors::named_feature(index, symbol.text, repository.get<runir::kr::features::Repository>(), *builders.features);
                }();
                if constexpr (std::same_as<FeatureTag, runir::kr::features::RelationTag>)
                {
                    features.relations.emplace(symbol.text, view.index());
                    urd::append(module_data.relation_features, view);
                }
                else if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::BooleanTag>)
                {
                    features.booleans.emplace(symbol.text, view.index());
                    urd::append(module_data.boolean_features, view);
                }
                else
                {
                    features.numericals.emplace(symbol.text, view.index());
                    urd::append(module_data.numerical_features, view);
                }
            }
            else
                throw std::logic_error("Feature " + symbol.text + ": its expression is not of its category.");
        },
        expression);
}

using runir::kr::parser::observations::append_conditions;
using runir::kr::parser::observations::append_effects;
using runir::kr::parser::observations::require_feature;

/// A relation feature by name, checked to be of `arity`.
auto require_relation(Repository& repository,
                       const ModuleFeatures& features,
                       const ast::Identifier& name,
                       std::size_t arity,
                       const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    const auto feature = require_feature(features.relations, name, diagnostics);
    if (const auto actual = runir::kr::features::arity(repository.view(feature)); actual != arity)
        diagnostics.throw_at(name, runir::kr::ArityMismatchError("relation feature " + name.text, arity, actual));
    return feature;
}

/// A call rule's argument feature, counted into `counts` by category: a relation feature of arity 1 binds a concept
/// argument, of arity 2 a role argument.
auto parse_call_argument(Repository& repository,
                         const ast::SymbolExpression& expression,
                         const ModuleFeatures& features,
                         SignatureCounts& counts,
                         const ygg::diagnostics::DiagnosticContext& diagnostics)
    -> urd::child_variant<boost::mp11::mp_transform<runir::kr::features::Feature, runir::kr::features::FeatureCategories>, Repository>
{
    const auto& name = expression.symbol;
    auto result = urd::child_variant<boost::mp11::mp_transform<runir::kr::features::Feature, runir::kr::features::FeatureCategories>, Repository> {};
    if (const auto it = features.relations.find(name.text); it != features.relations.end())
    {
        const auto view = repository.view(it->second);
        const auto arity = runir::kr::features::arity(view);
        if (arity == 1)
            ++counts.concepts;
        else if (arity == 2)
            ++counts.roles;
        else
            diagnostics.throw_at(name,
                                 runir::kr::InvalidExpressionError("Call-rule argument feature " + name.text + " has arity " + std::to_string(arity)
                                                                   + "; an argument has arity 1 or 2."));
        urd::assign(result, view);
    }
    else if (const auto boolean = features.booleans.find(name.text); boolean != features.booleans.end())
    {
        urd::assign(result, repository.view(boolean->second));
        ++counts.booleans;
    }
    else if (const auto numerical = features.numericals.find(name.text); numerical != features.numericals.end())
    {
        urd::assign(result, repository.view(numerical->second));
        ++counts.numericals;
    }
    else
        diagnostics.throw_at(name, runir::kr::UndefinedSymbolError("call-rule argument feature", name.text));
    return result;
}

template<RuleKind Kind>
auto intern_rule_variant(Repository& repository, runir::kr::policy::Builder& builder, urd::builder<Rule<Kind>, Repository>& built, const std::string& symbol)
{
    const auto rule = intern(repository, builder, built);
    auto variant_data = runir::kr::policy::checkout<policy::RuleVariant>(builder);
    variant_data->symbol = symbol;
    urd::assign(variant_data->variant, rule);
    return intern(repository, builder, *variant_data);
}

auto require_memory_state(const urd::Store<urd::map<std::string, urd::index<policy::MemoryState>>, urd::stable_refs>& memory_states,
                          const ast::Identifier& name,
                          const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    const auto it = memory_states.find(name.text);
    if (it == memory_states.end())
        diagnostics.throw_at(name, runir::kr::UndefinedSymbolError("memory state", name.text));
    return it->second;
}

template<typename RegisterMap>
auto require_register(const RegisterMap& registers, const ast::Identifier& name, const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    const auto it = registers.find(name.text);
    if (it == registers.end())
        diagnostics.throw_at(name, runir::kr::UndefinedSymbolError("register", name.text));
    return it->second;
}

auto find_module(const urd::Store<urd::map<std::string, urd::index<policy::ModuleSymbol>>, urd::stable_refs>& modules, const std::string& name)
{
    const auto it = modules.find(name);
    return it == modules.end() ? std::optional<urd::index<policy::ModuleSymbol>> {} : std::optional(it->second);
}

auto find_action(tyr::formalism::DomainView domain, const std::string& name)
{
    for (const auto action : domain.actions())
        if (action.name() == name)
            return std::optional(action);
    return std::optional<tyr::formalism::ActionVariantView<tyr::LiftedTag>> {};
}

void validate_do_action(tyr::formalism::DomainView domain, const ast::DoRule& rule, const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    const auto action = find_action(domain, rule.action.text);
    if (!action)
        diagnostics.throw_at(rule.action, runir::kr::UndefinedSymbolError("action in domain '" + domain.name().str() + "'", rule.action.text));

    const auto arity =
        std::visit([](const auto& alternative)
                   { return tyr::formalism::visit_instantaneous(alternative, [](const auto& instantaneous) { return instantaneous.original_arity(); }); },
                   action->variant());
    if (rule.arguments.size() != arity)
        diagnostics.throw_at(rule.action, runir::kr::ArityMismatchError("action " + rule.action.text, arity, rule.arguments.size()));
}

/// The arguments of a do rule, appended to its builder. A function of its own, not inline in parse_rule's visitor: clang
/// 18 crashes checking urd::append's constraints inside that generic lambda (Sema::tryCaptureVariable).
void append_do_arguments(Repository& repository,
                         const ast::DoRule& rule,
                         const ModuleFeatures& features,
                         const ygg::diagnostics::DiagnosticContext& diagnostics,
                         urd::builder<Rule<DoTag>, Repository>& data)
{
    data.arguments.reserve(rule.arguments.size());
    for (const auto& argument : rule.arguments)
        urd::append(data.arguments, repository.view(require_relation(repository, features, argument.symbol, 1, diagnostics)));
}

/// A concept rule: its action (by name, of its arity), its argument names, its x-conditions and x-effects. A function of its
/// own, not inline in parse_rule's visitor: clang 18 crashes on generic lambdas nested there.
auto parse_crule(Repository& repository,
                 runir::kr::policy::Builder& builder,
                 const ast::Crule& rule,
                 urd::index<policy::MemoryState> source,
                 urd::index<policy::MemoryState> target,
                 tyr::formalism::DomainView domain,
                 const ModuleFeatures& features,
                 const ModuleReferences& references,
                 const std::string& symbol,
                 ygg::diagnostics::DiagnosticContext& diagnostics)
{
    const auto action = find_action(domain, rule.action.text);
    if (!action)
        diagnostics.throw_at(rule.action, runir::kr::UndefinedSymbolError("action in domain '" + domain.name().str() + "'", rule.action.text));
    const auto arity =
        std::visit([](const auto& alternative)
                   { return tyr::formalism::visit_instantaneous(alternative, [](const auto& instantaneous) { return instantaneous.original_arity(); }); },
                   action->variant());
    if (rule.arguments.size() != arity)
        diagnostics.throw_at(rule.action, runir::kr::ArityMismatchError("action " + rule.action.text, arity, rule.arguments.size()));

    auto data = runir::kr::policy::checkout<Rule<CruleTag>>(builder);
    data->source = repository.view(source);
    data->target = repository.view(target);
    data->action_name = rule.action.text;
    append_conditions(repository, builder, rule.conditions, features.booleans, features.numericals, diagnostics, data->conditions);
    append_effects(repository, builder, rule.effects, features.booleans, features.numericals, diagnostics, data->effects);
    /// The action's argument names: a name's position is its argument's.
    auto arguments = urd::Store<urd::set<std::string>, urd::positional>(urd::layer { 0 });
    for (const auto& argument : rule.arguments)
    {
        if (!arguments.insert(argument.text).second)
            diagnostics.throw_at(argument, runir::kr::DuplicateDefinitionError("action argument", argument.text));
        data->argument_names.emplace_back(argument.text);
    }
    const auto object = [&](const ast::Object& written)
        -> std::variant<ArgumentPosition, urd::child<runir::kr::indexicals::Register<runir::kr::description_logic::ConceptTag>, Repository>>
    {
        if (const auto* argument = boost::get<ast::ArgumentObject>(&written.get()))
        {
            const auto found = arguments.find(argument->name.text);
            if (found == arguments.end())
                diagnostics.throw_at(argument->name, runir::kr::UndefinedSymbolError("action argument", argument->name.text));
            return ArgumentPosition { static_cast<ygg::uint_t>(arguments.position(found)) };
        }
        const auto& register_ = boost::get<ast::RegisterObject>(written.get());
        return urd::child<runir::kr::indexicals::Register<runir::kr::description_logic::ConceptTag>, Repository>(
            require_register(references.concept_registers.by_name, register_.name, diagnostics));
    };
    for (const auto& condition : rule.xconditions)
    {
        auto value = runir::kr::policy::checkout<XCondition>(builder);
        value->operation = condition.belongs ? ConditionOperation::BELONGS : ConditionOperation::NOT_BELONGS;
        value->object = object(condition.object);
        value->feature = repository.view(require_relation(repository, features, condition.feature, 1, diagnostics));
        urd::append(data->xconditions, intern(repository, builder, *value));
    }
    for (const auto& effect : rule.xeffects)
    {
        auto value = runir::kr::policy::checkout<XEffect>(builder);
        value->operation = effect.enter ? EffectOperation::ENTER : EffectOperation::EXIT;
        value->object = object(effect.object);
        value->feature = repository.view(require_relation(repository, features, effect.feature, 1, diagnostics));
        urd::append(data->xeffects, intern(repository, builder, *value));
    }
    return intern_rule_variant(repository, builder, *data, symbol);
}

template<BindingRuleKind Kind, typename RuleAst>
auto parse_binding_rule(
    Repository& repository,
    runir::kr::policy::Builder& builder,
    const RuleAst& rule,
    urd::index<policy::MemoryState> source,
    urd::index<policy::MemoryState> target,
    const ModuleFeatures& features,
    const ModuleReferences& references,
    const std::string& symbol,
    ygg::diagnostics::DiagnosticContext& diagnostics)
{
    using Category = RuleCategoryFor<Kind>;
    auto data = runir::kr::policy::checkout<Rule<Kind>>(builder);
    data->source = repository.view(source);
    data->target = repository.view(target);
    append_conditions(repository, builder, rule.conditions, features.booleans, features.numericals, diagnostics, data->conditions);
    append_effects(repository, builder, rule.effects, features.booleans, features.numericals, diagnostics, data->effects);
    if constexpr (std::same_as<Kind, ChooseTag<Category>>)
        for (const auto& term : rule.order)
        {
            auto value = checkout<OrderTerm>(builder);
            value->direction = term.direction;
            if (const auto it = features.booleans.find(term.feature.text); it != features.booleans.end())
                urd::assign(value->feature, repository.view(it->second));
            else if (const auto numerical_it = features.numericals.find(term.feature.text); numerical_it != features.numericals.end())
                urd::assign(value->feature, repository.view(numerical_it->second));
            else
                diagnostics.throw_at(term.feature, runir::kr::UndefinedSymbolError("Boolean or numerical ordering feature", term.feature.text));
            urd::append(data->order, repository.insert(*value, builder).first);
        }
    if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
    {
        data->feature = repository.view(require_relation(repository, features, rule.feature, 1, diagnostics));
        data->slot = repository.view(require_register(references.concept_registers.by_name, rule.slot, diagnostics));
    }
    else
    {
        data->feature = repository.view(require_relation(repository, features, rule.feature, 2, diagnostics));
        data->slot = repository.view(require_register(references.role_registers.by_name, rule.slot, diagnostics));
    }
    return intern_rule_variant(repository, builder, *data, symbol);
}

auto parse_rule(
    Repository& repository,
    runir::kr::policy::Builder& builder,
    const ast::Rule& rule,
    urd::index<policy::MemoryState> source,
    std::optional<urd::index<policy::MemoryState>> target,
    tyr::formalism::DomainView domain,
    const urd::Store<urd::map<std::string, urd::index<policy::ModuleSymbol>>, urd::stable_refs>& modules,
    const Signatures* signatures,
    const ModuleFeatures& features,
    const ModuleReferences& references,
    const std::string& symbol,
    ygg::diagnostics::DiagnosticContext& diagnostics)
{
    return boost::apply_visitor(
        [&]<typename RuleAst>(const RuleAst& concrete) -> RuleVariantView
        {
            if constexpr (requires { typename AstCategory<RuleAst>::Kind; })
            {
                using Kind = typename AstCategory<RuleAst>::Kind;
                return parse_binding_rule<Kind>(repository,
                                                builder,
                                                concrete,
                                                source,
                                                *target,
                                                features,
                                                references,
                                                symbol,
                                                diagnostics);
            }
            else if constexpr (std::same_as<RuleAst, ast::PolicyRule>)
            {
                auto data = runir::kr::policy::checkout<Rule<PolicyTag>>(builder);
                data->source = repository.view(source);
                data->target = repository.view(*target);
                append_conditions(repository, builder, concrete.conditions, features.booleans, features.numericals, diagnostics, data->conditions);
                append_effects(repository, builder, concrete.effects, features.booleans, features.numericals, diagnostics, data->effects);
                return intern_rule_variant(repository, builder, *data, symbol);
            }
            else if constexpr (std::same_as<RuleAst, ast::ControlRule>)
            {
                auto data = runir::kr::policy::checkout<Rule<ControlTag>>(builder);
                data->source = repository.view(source);
                data->target = repository.view(*target);
                append_conditions(repository, builder, concrete.conditions, features.booleans, features.numericals, diagnostics, data->conditions);
                return intern_rule_variant(repository, builder, *data, symbol);
            }
            else if constexpr (std::same_as<RuleAst, ast::DoRule>)
            {
                validate_do_action(domain, concrete, diagnostics);
                auto data = runir::kr::policy::checkout<Rule<DoTag>>(builder);
                data->source = repository.view(source);
                data->target = repository.view(*target);
                data->action_name = concrete.action.text;
                append_conditions(repository, builder, concrete.conditions, features.booleans, features.numericals, diagnostics, data->conditions);
                append_effects(repository, builder, concrete.effects, features.booleans, features.numericals, diagnostics, data->effects);
                append_do_arguments(repository, concrete, features, diagnostics, *data);
                return intern_rule_variant(repository, builder, *data, symbol);
            }
            else if constexpr (std::same_as<RuleAst, ast::ActionRule>)
            {
                const auto action = find_action(domain, concrete.action.text);
                if (!action)
                    diagnostics.throw_at(concrete.action,
                                         runir::kr::UndefinedSymbolError("action in domain '" + domain.name().str() + "'", concrete.action.text));
                const auto feature = require_feature(features.relations, concrete.feature, diagnostics);
                if (const auto arity = runir::kr::features::arity(repository.view(feature)); arity != action->arity())
                    diagnostics.throw_at(concrete.feature, runir::kr::ArityMismatchError("action " + concrete.action.text, action->arity(), arity));
                auto data = runir::kr::policy::checkout<Rule<ActionTag>>(builder);
                data->source = repository.view(source);
                data->target = repository.view(*target);
                data->action_name = concrete.action.text;
                data->feature = repository.view(feature);
                append_conditions(repository, builder, concrete.conditions, features.booleans, features.numericals, diagnostics, data->conditions);
                append_effects(repository, builder, concrete.effects, features.booleans, features.numericals, diagnostics, data->effects);
                return intern_rule_variant(repository, builder, *data, symbol);
            }
            else if constexpr (std::same_as<RuleAst, ast::CallRule>)
            {
                auto data = runir::kr::policy::checkout<Rule<CallTag>>(builder);
                data->source = repository.view(source);
                data->target = repository.view(*target);
                append_conditions(repository, builder, concrete.conditions, features.booleans, features.numericals, diagnostics, data->conditions);
                if (const auto callee = find_module(modules, concrete.callee.text))
                    data->callee = repository.view(*callee);
                else
                {
                    auto symbol_data = runir::kr::policy::checkout<policy::ModuleSymbol>(builder);
                    symbol_data->name = concrete.callee.text;
                    data->callee = intern(repository, builder, *symbol_data);
                }
                data->arguments.reserve(concrete.arguments.size());
                auto counts = SignatureCounts {};
                for (const auto& argument : concrete.arguments)
                    data->arguments.push_back(parse_call_argument(repository, argument, features, counts, diagnostics));
                if (signatures)
                {
                    const auto& expected = signatures->at(concrete.callee.text);
                    if (counts != expected)
                        diagnostics.throw_at(concrete,
                                             runir::kr::InvalidExpressionError("Call to module " + concrete.callee.text + " has argument signature "
                                                                               + signature_text(counts) + "; expected " + signature_text(expected)));
                }
                append_effects(repository, builder, concrete.effects, features.booleans, features.numericals, diagnostics, data->effects);
                return intern_rule_variant(repository, builder, *data, symbol);
            }
            else if constexpr (std::same_as<RuleAst, ast::Crule>)
            {
                return parse_crule(repository,
                                   builder,
                                   concrete,
                                   source,
                                   *target,
                                   domain,
                                   features,
                                   references,
                                   symbol,
                                   diagnostics);
            }
            else if constexpr (std::same_as<RuleAst, ast::BacktrackRule>)
            {
                auto data = runir::kr::policy::checkout<Rule<BacktrackTag>>(builder);
                data->source = repository.view(source);
                append_conditions(repository, builder, concrete.conditions, features.booleans, features.numericals, diagnostics, data->conditions);
                return intern_rule_variant(repository, builder, *data, symbol);
            }
        },
        rule.get());
}

}  // namespace

namespace
{

ModuleView lower_module(const ast::Module& ast,
                        tyr::formalism::DomainView domain,
                        Repository& repository,
                        ParserBuilders& builders,
                        ygg::diagnostics::DiagnosticContext& diagnostics,
                        const urd::Store<urd::map<std::string, urd::index<policy::ModuleSymbol>>, urd::stable_refs>& module_symbols,
                        const Signatures* signatures)
{
    validate_module_declarations(ast, diagnostics);
    auto references = ModuleReferences {};
    references.repository = &repository.get<runir::kr::features::Repository>();
    references.builder = builders.features;

    auto memory_states = urd::Store<urd::map<std::string, urd::index<policy::MemoryState>>, urd::stable_refs> {};
    for (const auto& state : ast.memory_states)
    {
        auto state_data = runir::kr::policy::checkout<policy::MemoryState>(*builders.policy);
        state_data->name = state.value.text;
        if (!memory_states.emplace(state.value.text, intern(repository, *builders.policy, *state_data).index()).second)
            diagnostics.throw_at(state.value, runir::kr::DuplicateDefinitionError("memory state", state.value.text));
    }

    const auto entry = memory_states.find(ast.entry.text);
    if (entry == memory_states.end())
        diagnostics.throw_at(ast.entry, runir::kr::UndefinedSymbolError("memory state", ast.entry.text));

    auto data = runir::kr::policy::checkout<Module>(*builders.policy);
    data->symbol = repository.view(module_symbols.at(ast.name.text));
    data->entry_memory_state = repository.view(entry->second);

    auto concept_argument = static_cast<ygg::uint_t>(0);
    auto role_argument = static_cast<ygg::uint_t>(0);
    auto boolean_argument = static_cast<ygg::uint_t>(0);
    auto numerical_argument = static_cast<ygg::uint_t>(0);
    for (const auto& argument : ast.arguments)
        append_argument(repository, *builders.indexicals, *data, references, argument, concept_argument, role_argument, boolean_argument, numerical_argument);

    auto concept_register = static_cast<ygg::uint_t>(0);
    auto role_register = static_cast<ygg::uint_t>(0);
    for (const auto& reg : ast.registers)
    {
        boost::apply_visitor(
            [&]<typename Concrete>(const Concrete& concrete)
            {
                using Category = AstCategoryT<Concrete>;
                if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
                {
                    auto reg_data = runir::kr::indexicals::checkout<runir::kr::indexicals::Register<Category>>(*builders.indexicals);
                    reg_data->name = concrete.symbol.text;
                    reg_data->identifier = runir::kr::description_logic::RegisterIdentifier<Category>(concept_register++);
                    const auto interned = repository.get<runir::kr::features::Repository>().get<runir::kr::indexicals::Repository>().insert(*reg_data, *builders.indexicals).first;
                    const auto index = interned.index();
                    urd::append(data->concept_registers, interned);
                    references.concept_registers.by_name.emplace(concrete.symbol.text, index);
                    references.concept_registers.by_identifier.push_back(index);
                }
                else if constexpr (std::same_as<Category, runir::kr::description_logic::RoleTag>)
                {
                    auto reg_data = runir::kr::indexicals::checkout<runir::kr::indexicals::Register<Category>>(*builders.indexicals);
                    reg_data->name = concrete.symbol.text;
                    reg_data->identifier = runir::kr::description_logic::RegisterIdentifier<Category>(role_register++);
                    const auto interned = repository.get<runir::kr::features::Repository>().get<runir::kr::indexicals::Repository>().insert(*reg_data, *builders.indexicals).first;
                    const auto index = interned.index();
                    urd::append(data->role_registers, interned);
                    references.role_registers.by_name.emplace(concrete.symbol.text, index);
                    references.role_registers.by_identifier.push_back(index);
                }
            },
            reg.get());
    }

    for (const auto& state : ast.memory_states)
        urd::append(data->memory_states, repository.view(memory_states.at(state.value.text)));
    if (ast.datalog && !ast.datalog->empty())
        data->datalog = diagnostics.source(ast.datalog->front(), ast.datalog->back());

    auto features = ModuleFeatures {};
    // Features may name each other and read Datalog heads, in any order; each is parsed at its first reference.
    auto resolver = runir::kr::parser::datalog::FeatureResolver(diagnostics);
    // The heads that features read are the program's outputs; the others are evaluated only as far as those need.
    auto read_heads = urd::Store<urd::set<std::string>, urd::sorted>();
    HeadNames { &read_heads }(ast.features);
    auto section = runir::kr::parser::datalog::DatalogSection(ast.datalog ? &*ast.datalog : nullptr,
                                                              std::move(read_heads),
                                                              domain,
                                                              repository.get<runir::kr::features::Repository>().get<runir::kr::description_logic::Repository>(),
                                                              *builders.dl,
                                                              resolver,
                                                              references,
                                                              diagnostics);
    references.features = &resolver;
    references.datalog = &section;
    const auto context = ConstructorContext { repository.get<runir::kr::features::Repository>().get<runir::kr::description_logic::Repository>(), *builders.dl, diagnostics, &references };
    for (const auto& feature : ast.features)
        boost::apply_visitor(
            [&]<typename Concrete>(const Concrete& concrete)
            {
                if (section.defines(concrete.symbol.text))
                    diagnostics.throw_at(concrete.symbol, runir::kr::DuplicateDefinitionError("feature", concrete.symbol.text));
                resolver.declare(concrete.symbol,
                                 [&]() -> runir::kr::parser::datalog::FeatureReference
                                 {
                                     if constexpr (std::same_as<Concrete, ast::QueryFeature>)
                                         return runir::kr::parser::ext_constructors::intern_relational_feature<runir::kr::features::RelationTag>(
                                                    runir::kr::parser::ext_constructors::parse_query(concrete.expression, domain, context),
                                                    concrete.symbol.text,
                                                    repository.get<runir::kr::features::Repository>(),
                                                    *builders.features)
                                             .index();
                                     else if constexpr (requires { concrete.head; })
                                         return parse_head_feature(concrete, concrete.symbol, context);
                                     else if constexpr (runir::kr::description_logic::BooleanOrNumericalTag<AstCategoryT<Concrete>>)
                                         return runir::kr::parser::ext_constructors::parse_feature(concrete.expression, domain, context);
                                     else
                                         return parse_constructor(concrete.expression, domain, context).index();
                                 });
            },
            feature.get());
    for (const auto& feature : ast.features)
    {
        boost::apply_visitor(
            [&]<typename Concrete>(const Concrete& concrete)
            {
                using FeatureTag = runir::kr::features::feature_category_t<AstCategoryT<Concrete>>;
                append_feature<FeatureTag>(repository, builders, *data, concrete.symbol, *resolver.resolve(concrete.symbol), features);
            },
            feature.get());
    }
    section.validate(ast.name);

    data->memory_transitions.reserve(ast.rule_entries.size());
    for (const auto& transition : ast.rule_entries)
    {
        data->memory_transitions.emplace_back();
        auto& parsed_transition = data->memory_transitions.back();
        parsed_transition.reserve(transition.rules.size());
        const auto source = require_memory_state(memory_states, transition.source, diagnostics);
        const auto target = transition.target ? std::optional(require_memory_state(memory_states, *transition.target, diagnostics)) : std::nullopt;
        for (const auto& rule : transition.rules)
            urd::append(parsed_transition,
                        parse_rule(repository,
                                   *builders.policy,
                                   rule,
                                   source,
                                   target,
                                   domain,
                                   module_symbols,
                                   signatures,
                                   features,
                                   references,
                                   transition.symbol.text,
                                   diagnostics));
    }

    // A :reset-spo section makes the module indexical; its pairs are closed transitively and must stay acyclic.
    if (ast.reset_pairs)
    {
        data->indexical = true;
        auto ordered = urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::features::RelationTag>>>> {};
        for (const auto& [name, index] : features.relations)
            if (runir::kr::features::arity(repository.view(index)) == 1)
                ordered.push_back(index);
        const auto width = ordered.size();
        const auto ordinal = [&](auto index) { return static_cast<std::size_t>(std::find(ordered.begin(), ordered.end(), index) - ordered.begin()); };
        using Successors = urd::Store<urd::set<std::size_t>, urd::dense>;
        auto closure = urd::Store<urd::sequence<Successors>>(width, Successors {});
        for (const auto& pair : *ast.reset_pairs)
            closure[ordinal(require_relation(repository, features, pair.before, 1, diagnostics))].insert(
                ordinal(require_relation(repository, features, pair.after, 1, diagnostics)));
        for (std::size_t middle = 0; middle < width; ++middle)
            for (std::size_t before = 0; before < width; ++before)
                if (closure[before].contains(middle))
                    closure[before] |= closure[middle];
        for (const auto& pair : *ast.reset_pairs)
            if (const auto before = ordinal(require_relation(repository, features, pair.before, 1, diagnostics)); closure[before].contains(before))
                diagnostics.throw_at(pair, runir::kr::InvalidExpressionError("Reset precedence must be acyclic and irreflexive."));
        for (std::size_t before = 0; before < width; ++before)
            for (const auto after : closure[before])
            {
                auto& pair = data->reset_pairs.emplace_back();
                pair.before = repository.view(ordered[before]);
                pair.after = repository.view(ordered[after]);
            }
    }

    return intern(repository, *builders.policy, *data);
}

template<typename Function>
void with_diagnostic_scope(ygg::diagnostics::DiagnosticContext& diagnostics, const ygg::diagnostics::StringErrorHandler* error_handler, Function&& function)
{
    if (error_handler)
    {
        auto scope = ygg::diagnostics::DiagnosticContext::Scope(diagnostics, *error_handler);
        std::forward<Function>(function)();
    }
    else
    {
        std::forward<Function>(function)();
    }
}

/// Checks that module names are unique and that call rules name a module; returns the modules' signatures, which the
/// call rules' arguments are checked against when parsed (their relation features' arities are known only then).
Signatures validate_module_set(const urd::Store<urd::sequence<ast::Module>>& modules,
                               ygg::diagnostics::DiagnosticContext& diagnostics,
                               const urd::Store<urd::sequence<ygg::diagnostics::StringErrorHandler>, urd::stable_refs>* error_handlers = nullptr)
{
    auto signatures = Signatures {};
    for (std::size_t i = 0; i < modules.size(); ++i)
    {
        const auto& module_ = modules[i];
        const auto* error_handler = error_handlers ? &(*error_handlers)[i] : nullptr;
        with_diagnostic_scope(diagnostics,
                              error_handler,
                              [&]
                              {
                                  if (!signatures.emplace(module_.name.text, signature_counts(module_)).second)
                                      diagnostics.throw_at(module_.name, runir::kr::DuplicateDefinitionError("module", module_.name.text));
                              });
    }

    for (std::size_t i = 0; i < modules.size(); ++i)
    {
        const auto& module_ = modules[i];
        const auto* error_handler = error_handlers ? &(*error_handlers)[i] : nullptr;
        with_diagnostic_scope(diagnostics,
                              error_handler,
                              [&]
                              {
                                  for (const auto& transition : module_.rule_entries)
                                      for (const auto& rule : transition.rules)
                                          boost::apply_visitor(
                                              [&]<typename RuleAst>(const RuleAst& concrete)
                                              {
                                                  if constexpr (std::same_as<RuleAst, ast::CallRule>)
                                                      if (!signatures.contains(concrete.callee.text))
                                                          diagnostics.throw_at(concrete.callee, runir::kr::UndefinedSymbolError("module", concrete.callee.text));
                                              },
                                              rule.get());
                              });
    }
    return signatures;
}

Signatures validate_program(const ast::Program& program, ygg::diagnostics::DiagnosticContext& diagnostics)
{
    auto signatures = validate_module_set(program.modules, diagnostics);

    auto module_names = urd::Store<urd::set<std::string>, urd::stable_refs> {};
    auto entry_has_arguments = false;
    for (const auto& module_ : program.modules)
    {
        module_names.emplace(module_.name.text);
        if (module_.name.text == program.entry.text)
            entry_has_arguments = !module_.arguments.empty();
    }

    if (!module_names.contains(program.entry.text))
        diagnostics.throw_at(program.entry, runir::kr::UndefinedSymbolError("module", program.entry.text));
    if (entry_has_arguments)
        diagnostics.throw_at(program.entry, runir::kr::InvalidExpressionError("Module program entry must not declare formal arguments: " + program.entry.text));
    return signatures;
}

}  // namespace

ModuleView parse_module(const std::string& description, tyr::formalism::DomainView domain, Repository& repository)
{
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(description.cbegin(), description.cend(), diagnostic_output);
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto scope = ygg::diagnostics::DiagnosticContext::Scope(diagnostics, error_handler);
    auto ast = runir::kr::policy::ast::Module {};
    parser::parse_module_ast(description, ast, error_handler);
    auto description_logic_builder = runir::kr::description_logic::Builder {};
    auto policy_builder = runir::kr::policy::Builder {};
    auto indexicals_builder = runir::kr::indexicals::Builder {};
    auto features_builder = runir::kr::features::Builder {};
    auto builders = ParserBuilders { &description_logic_builder, &policy_builder, &indexicals_builder, &features_builder };
    auto symbol_data = runir::kr::policy::checkout<policy::ModuleSymbol>(policy_builder);
    symbol_data->name = ast.name.text;
    auto module_symbols = urd::Store<urd::map<std::string, urd::index<policy::ModuleSymbol>>, urd::stable_refs> {
        { ast.name.text, intern(repository, policy_builder, *symbol_data).index() }
    };
    return lower_module(ast, domain, repository, builders, diagnostics, module_symbols, nullptr);
}

ProgramView parse_program(const std::string& description, tyr::formalism::DomainView domain, Repository& repository)
{
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(description.cbegin(), description.cend(), diagnostic_output);
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto scope = ygg::diagnostics::DiagnosticContext::Scope(diagnostics, error_handler);
    auto ast = runir::kr::policy::ast::Program {};
    parser::parse_program_ast(description, ast, error_handler);
    const auto signatures = validate_program(ast, diagnostics);

    auto description_logic_builder = runir::kr::description_logic::Builder {};
    auto policy_builder = runir::kr::policy::Builder {};
    auto indexicals_builder = runir::kr::indexicals::Builder {};
    auto features_builder = runir::kr::features::Builder {};
    auto builders = ParserBuilders { &description_logic_builder, &policy_builder, &indexicals_builder, &features_builder };
    auto module_symbols = urd::Store<urd::map<std::string, urd::index<policy::ModuleSymbol>>, urd::stable_refs> {};
    for (const auto& module_ : ast.modules)
    {
        auto symbol_data = runir::kr::policy::checkout<policy::ModuleSymbol>(policy_builder);
        symbol_data->name = module_.name.text;
        module_symbols.emplace(module_.name.text, intern(repository, policy_builder, *symbol_data).index());
    }
    auto module_indices_by_name = urd::Store<urd::map<std::string, urd::index<Module>>, urd::stable_refs> {};
    auto data = runir::kr::policy::checkout<Program>(policy_builder);
    data->modules.reserve(ast.modules.size());

    for (const auto& module_ : ast.modules)
    {
        auto view = lower_module(module_, domain, repository, builders, diagnostics, module_symbols, &signatures);
        urd::append(data->modules, view);
        module_indices_by_name.emplace(module_.name.text, view.index());
    }

    data->entry_mod = repository.view(module_indices_by_name.at(ast.entry.text));
    return intern(repository, policy_builder, *data);
}

urd::Store<urd::sequence<ModuleView>>
parse_modules(const urd::Store<urd::sequence<std::string>>& descriptions, tyr::formalism::DomainView domain, Repository& repository)
{
    auto asts = urd::Store<urd::sequence<ast::Module>>(descriptions.size());
    auto diagnostic_outputs = urd::Store<urd::sequence<std::ostringstream>>(descriptions.size());
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto error_handlers = urd::Store<urd::sequence<ygg::diagnostics::StringErrorHandler>, urd::stable_refs> {};

    for (std::size_t i = 0; i < descriptions.size(); ++i)
    {
        auto& error_handler = error_handlers.emplace_back(descriptions[i].cbegin(), descriptions[i].cend(), diagnostic_outputs[i]);
        auto scope = ygg::diagnostics::DiagnosticContext::Scope(diagnostics, error_handler);
        parser::parse_module_ast(descriptions[i], asts[i], error_handler);
    }

    const auto signatures = validate_module_set(asts, diagnostics, &error_handlers);

    auto description_logic_builder = runir::kr::description_logic::Builder {};
    auto policy_builder = runir::kr::policy::Builder {};
    auto indexicals_builder = runir::kr::indexicals::Builder {};
    auto features_builder = runir::kr::features::Builder {};
    auto builders = ParserBuilders { &description_logic_builder, &policy_builder, &indexicals_builder, &features_builder };
    auto result = urd::Store<urd::sequence<ModuleView>> {};
    result.reserve(asts.size());
    auto module_symbols = urd::Store<urd::map<std::string, urd::index<policy::ModuleSymbol>>, urd::stable_refs> {};
    for (const auto& ast : asts)
    {
        auto symbol_data = runir::kr::policy::checkout<policy::ModuleSymbol>(policy_builder);
        symbol_data->name = ast.name.text;
        module_symbols.emplace(ast.name.text, intern(repository, policy_builder, *symbol_data).index());
    }
    for (std::size_t i = 0; i < asts.size(); ++i)
    {
        auto scope = ygg::diagnostics::DiagnosticContext::Scope(diagnostics, error_handlers[i]);
        auto view = lower_module(asts[i], domain, repository, builders, diagnostics, module_symbols, &signatures);
        result.push_back(view);
    }
    return result;
}

}  // namespace runir::kr::policy
