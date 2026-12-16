// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/syntax/parser.hpp"

#include "kr/parser/datalog.hpp"
#include "kr/features/syntax/ast_builder.hpp"
#include "kr/indexicals/adaptors/syntax/ast_builder.hpp"
#include "kr/parser/observations.hpp"
#include "kr/parser/resolution.hpp"
#include "runir/kr/description_logic/syntax/canonicalization.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/features/syntax/arity.hpp"
#include "runir/kr/errors.hpp"
#include <yggdrasil/diagnostics/x3.hpp>
#include "runir/kr/policy/syntax/canonicalization.hpp"
#include "runir/kr/policy/syntax/parser/parser.hpp"
#include "runir/kr/arithmetic/syntax/parser/ast_adapted.hpp"
#include "runir/kr/description_logic/syntax/parser/ast_adapted.hpp"
#include "runir/kr/features/syntax/parser/ast_adapted.hpp"
#include "runir/kr/indexicals/syntax/parser/ast_adapted.hpp"
#include "runir/kr/measures/syntax/parser/ast_adapted.hpp"
#include "runir/kr/policy/syntax/parser/ast_adapted.hpp"
#include "runir/kr/propositional/syntax/parser/ast_adapted.hpp"
#include "runir/kr/relational/expression/syntax/parser/ast_adapted.hpp"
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
#include <urd/repr/maps/unordered_flat_map.hpp>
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
/// Walks an abstract syntax tree and calls `visit` on every node it accepts (its children are not walked).
template<typename Visit>
struct AstWalk
{
    Visit visit;

    template<typename T>
    void operator()(const T& node) const
    {
        if constexpr (std::invocable<const Visit&, const T&>)
            visit(node);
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

template<typename Node, typename Visit>
void walk(const Node& node, Visit visit)
{ AstWalk<Visit> { std::move(visit) }(node); }

using runir::kr::features::AstContext;

/// The module's registers by name, which binding rules and concept rules name.
struct ModuleRegisters
{
    urd::Store<urd::map<std::string, urd::index<runir::kr::indexicals::Register>>, urd::stable_refs> indices;
    urd::Store<urd::map<std::string, std::size_t>, urd::stable_refs> arities;
};

struct ParserBuilders
{
    runir::kr::policy::Builder* policy;
    runir::kr::indexicals::Builder* indexicals;
};


/// A feature that reads a head of the module's :datalog section, named `symbol`: a set of object tuples of the head's
/// arity, a Boolean over a nullary head, or a numerical over a unary one (its least value).
template<runir::kr::features::FeatureTag Category>
runir::kr::features::FeatureReference parse_head_feature(const ast::HeadFeature<Category>& feature,
                                                         const ast::Identifier& symbol,
                                                         const runir::kr::parser::datalog::DatalogSection& section,
                                                         runir::kr::features::Repository& repository,
                                                         runir::kr::features::Builder& builder,
                                                         const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    const auto head = section.head(feature.head);
    if (!head)
        diagnostics.throw_at(feature.head, runir::kr::UndefinedSymbolError("Datalog head", feature.head.text));
    const auto arity = repository.view(head->relation).arity();
    if constexpr (!std::same_as<Category, runir::kr::features::RelationTag>)
    {
        const auto expected = std::same_as<Category, runir::kr::features::BooleanTag> ? std::size_t { 0 } : std::size_t { 1 };
        if (arity != expected)
            diagnostics.throw_at(feature.head,
                                 runir::kr::InvalidExpressionError("Datalog head " + feature.head.text + ": a " + Category::keyword + " feature reads a head of arity "
                                                                   + std::to_string(expected) + ", not " + std::to_string(arity) + "."));
    }
    auto concrete = runir::kr::features::checkout<runir::kr::datalog::adaptors::ConcreteFeature<Category>>(builder);
    urd::assign(concrete->program, repository.view(head->program));
    concrete->relation = head->relation.value;
    return runir::kr::features::intern_concrete_feature<Category>(repository.insert(*concrete, builder).first, symbol.text, repository, builder).index();
}

template<typename T>
auto intern(Repository& repository, runir::kr::policy::Builder& builder, urd::builder<T, Repository>& built)
{ return repository.insert(built, builder).first; }

template<typename T>
struct AstCategory
{
};

template<runir::kr::features::BooleanOrNumericalTag Category>
struct AstCategory<ast::Argument<Category>>
{
    using Type = Category;
};

template<>
struct AstCategory<ast::RelationArgument>
{
    using Type = runir::kr::features::RelationTag;
};

template<runir::kr::features::FeatureTag Category>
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
struct AstCategory<ast::LoadRule>
{
    using Kind = LoadTag;
};

template<>
struct AstCategory<ast::ChooseRule>
{
    using Kind = ChooseTag;
};

template<typename T>
using AstCategoryT = typename AstCategory<std::remove_cvref_t<T>>::Type;

template<runir::kr::features::FeatureTag Category, typename Argument>
auto intern_argument(Repository& repository, runir::kr::indexicals::Builder& builder, const Argument& argument, ygg::uint_t identifier)
{
    auto data = runir::kr::indexicals::checkout<runir::kr::indexicals::Argument<Category>>(builder);
    data->name = argument.symbol.text;
    if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
        data->arity = argument.arity;
    data->identifier = runir::kr::features::ArgumentIdentifier<Category>(identifier);
    return repository.get<runir::kr::features::Repository>().get<runir::kr::indexicals::Repository>().insert(*data, builder).first;
}

/// A module's arguments as a call passes them: the arities of its relation arguments in order, and the counts of its
/// Boolean and numerical ones.
struct SignatureCounts
{
    std::vector<std::size_t> relations;
    std::size_t booleans = 0;
    std::size_t numericals = 0;

    bool operator==(const SignatureCounts&) const noexcept = default;
};

std::string signature_text(const SignatureCounts& counts)
{
    auto relations = std::string();
    for (const auto arity : counts.relations)
        relations += (relations.empty() ? "" : " ") + std::to_string(arity);
    return "relation arities=(" + relations + "), boolean=" + std::to_string(counts.booleans) + ", numerical=" + std::to_string(counts.numericals);
}

/// Per module name, its arguments by category: a call to it passes as many, relations of the same arities.
using Signatures = urd::Store<urd::map<std::string, SignatureCounts>, urd::stable_refs>;

SignatureCounts signature_counts(const ast::Module& module_)
{
    auto result = SignatureCounts {};
    for (const auto& argument : module_.arguments)
        boost::apply_visitor(
            [&]<typename Concrete>(const Concrete& concrete)
            {
                using Category = AstCategoryT<Concrete>;
                if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
                    result.relations.push_back(concrete.arity);
                else if constexpr (std::same_as<Category, runir::kr::features::BooleanTag>)
                    ++result.booleans;
                else
                    ++result.numericals;
            },
            argument.get());
    return result;
}

void validate_module_declarations(const ast::Module& module_, const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    auto relation_arguments = urd::Store<urd::set<std::string>, urd::stable_refs> {};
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
                if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
                    add_argument(relation_arguments, concrete.symbol, "relation");
                else if constexpr (std::same_as<Category, runir::kr::features::BooleanTag>)
                    add_argument(boolean_arguments, concrete.symbol, "boolean");
                else if constexpr (std::same_as<Category, runir::kr::features::NumericalTag>)
                    add_argument(numerical_arguments, concrete.symbol, "numerical");
            },
            argument.get());
    }

    auto registers = urd::Store<urd::set<std::string>, urd::stable_refs> {};
    for (const auto& reg : module_.registers)
        if (!registers.emplace(reg.symbol.text).second)
            diagnostics.throw_at(reg.symbol, runir::kr::DuplicateDefinitionError("register", reg.symbol.text));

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
                     runir::kr::features::Names& names,
                     runir::kr::features::Builder& features_builder,
                     const ast::ArgumentVariant& argument,
                     ygg::uint_t& relation_identifier,
                     ygg::uint_t& boolean_identifier,
                     ygg::uint_t& numerical_identifier)
{
    boost::apply_visitor(
        [&]<typename Concrete>(const Concrete& concrete)
        {
            using Category = AstCategoryT<Concrete>;
            auto& features = repository.get<runir::kr::features::Repository>();
            if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
            {
                const auto interned = intern_argument<Category>(repository, builder, concrete, relation_identifier++);
                urd::append(data.relation_arguments, interned);
                names.relation_arguments.push_back(
                    { concrete.symbol.text, runir::kr::indexicals::adaptors::intern_feature<Category>(interned.index(), features, features_builder).index() });
            }
            else if constexpr (std::same_as<Category, runir::kr::features::BooleanTag>)
            {
                const auto interned = intern_argument<Category>(repository, builder, concrete, boolean_identifier++);
                urd::append(data.boolean_arguments, interned);
                names.boolean_arguments.push_back(
                    { concrete.symbol.text, runir::kr::indexicals::adaptors::intern_feature<Category>(interned.index(), features, features_builder).index() });
            }
            else
            {
                const auto interned = intern_argument<Category>(repository, builder, concrete, numerical_identifier++);
                urd::append(data.numerical_arguments, interned);
                names.numerical_arguments.push_back(
                    { concrete.symbol.text, runir::kr::indexicals::adaptors::intern_feature<Category>(interned.index(), features, features_builder).index() });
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
    FeatureMap<runir::kr::features::BooleanTag> booleans;
    FeatureMap<runir::kr::features::NumericalTag> numericals;
};

/// Appends a named feature of the module.
void append_feature(Repository& repository, urd::builder<Module, Repository>& module_data, const std::string& symbol, const runir::kr::features::FeatureReference& feature, ModuleFeatures& features)
{
    std::visit(
        [&]<runir::kr::features::FeatureTag FeatureTag>(urd::index<runir::kr::features::Feature<FeatureTag>> index)
        {
            const auto view = repository.view(index);
            if constexpr (std::same_as<FeatureTag, runir::kr::features::RelationTag>)
            {
                features.relations.emplace(symbol, index);
                urd::append(module_data.relation_features, view);
            }
            else if constexpr (std::same_as<FeatureTag, runir::kr::features::BooleanTag>)
            {
                features.booleans.emplace(symbol, index);
                urd::append(module_data.boolean_features, view);
            }
            else
            {
                features.numericals.emplace(symbol, index);
                urd::append(module_data.numerical_features, view);
            }
        },
        feature);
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

/// A call rule's argument feature, counted into `counts` by category (a relation feature with its arity).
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
        counts.relations.push_back(runir::kr::features::arity(view));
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

/// A register by name, checked to be of `arity`.
auto require_register(const ModuleRegisters& registers, const ast::Identifier& name, std::size_t arity, const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    const auto it = registers.indices.find(name.text);
    if (it == registers.indices.end())
        diagnostics.throw_at(name, runir::kr::UndefinedSymbolError("register", name.text));
    if (const auto actual = registers.arities.at(name.text); actual != arity)
        diagnostics.throw_at(name, runir::kr::ArityMismatchError("register " + name.text, arity, actual));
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
                 const ModuleRegisters& registers,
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
        -> std::variant<ArgumentPosition, urd::child<runir::kr::indexicals::Register, Repository>>
    {
        if (const auto* argument = boost::get<ast::ArgumentObject>(&written.get()))
        {
            const auto found = arguments.find(argument->name.text);
            if (found == arguments.end())
                diagnostics.throw_at(argument->name, runir::kr::UndefinedSymbolError("action argument", argument->name.text));
            return ArgumentPosition { static_cast<ygg::uint_t>(arguments.position(found)) };
        }
        const auto& register_ = boost::get<ast::RegisterObject>(written.get());
        return urd::child<runir::kr::indexicals::Register, Repository>(require_register(registers, register_.name, 1, diagnostics));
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
    const ModuleRegisters& registers,
    const std::string& symbol,
    ygg::diagnostics::DiagnosticContext& diagnostics)
{
    auto data = runir::kr::policy::checkout<Rule<Kind>>(builder);
    data->source = repository.view(source);
    data->target = repository.view(target);
    append_conditions(repository, builder, rule.conditions, features.booleans, features.numericals, diagnostics, data->conditions);
    append_effects(repository, builder, rule.effects, features.booleans, features.numericals, diagnostics, data->effects);
    if constexpr (std::same_as<Kind, ChooseTag>)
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
    const auto feature = require_feature(features.relations, rule.feature, diagnostics);
    data->feature = repository.view(feature);
    data->slot = repository.view(require_register(registers, rule.slot, runir::kr::features::arity(repository.view(feature)), diagnostics));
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
    const ModuleRegisters& registers,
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
                                                registers,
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
                                   registers,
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

/// Builds a module's named features into `names`, each after what it reads: a feature after the features its expression
/// names, a Datalog head's feature after the :datalog section, the section after the features its rules read. A cycle is
/// an error.
class FeatureOrder
{
public:
    FeatureOrder(const ast::Module& module_, runir::kr::parser::datalog::DatalogSection& section, const AstContext& context, runir::kr::features::Names& names) :
        m_section(&section),
        m_context(context),
        m_names(&names)
    {
        for (const auto& feature : module_.features)
            boost::apply_visitor(
                [&](const auto& concrete)
                {
                    if (section.defines(concrete.symbol.text) || !m_declarations.emplace(concrete.symbol.text, &feature).second)
                        context.diagnostics.throw_at(concrete.symbol, runir::kr::DuplicateDefinitionError("feature", concrete.symbol.text));
                },
                feature.get());
    }

    void build_all(const ast::Module& module_)
    {
        for (const auto& feature : module_.features)
            boost::apply_visitor([&](const auto& concrete) { build(concrete.symbol); }, feature.get());
        build_section(module_.name);
    }

private:
    runir::kr::parser::datalog::DatalogSection* m_section;
    AstContext m_context;
    runir::kr::features::Names* m_names;
    urd::Store<urd::map<std::string, const ast::FeatureVariant*>> m_declarations;
    /// The features being built, outermost first; the section is being built from m_section_depth on.
    urd::Store<urd::sequence<std::string>> m_stack;
    std::optional<std::size_t> m_section_depth;
    bool m_section_built = false;

    /// The feature named `reference`, if it is one of the module's.
    void build(const ast::Identifier& reference)
    {
        const auto declaration = m_declarations.find(reference.text);
        if (declaration == m_declarations.end() || m_names->features.contains(reference.text))
            return;
        if (const auto it = std::ranges::find(m_stack, reference.text); it != m_stack.end())
        {
            if (m_section_depth && static_cast<std::size_t>(it - m_stack.begin()) < *m_section_depth)
                m_context.diagnostics.throw_at(reference,
                                               runir::kr::InvalidExpressionError("A Datalog rule reads " + m_stack[*m_section_depth]
                                                                                 + ", a feature that reads the program's heads; define it as a rule."));
            auto cycle = std::string();
            for (auto i = it; i != m_stack.end(); ++i)
                cycle += *i + " -> ";
            m_context.diagnostics.throw_at(reference,
                                           runir::kr::InvalidExpressionError("Feature `" + reference.text + "` depends on itself: " + cycle + reference.text + "."));
        }
        m_stack.push_back(reference.text);
        const auto feature = boost::apply_visitor(
            [&]<typename Concrete>(const Concrete& concrete) -> runir::kr::features::FeatureReference
            {
                if constexpr (requires { concrete.head; })
                {
                    build_section(concrete.head);
                    return parse_head_feature(concrete, concrete.symbol, *m_section, m_context.repository, m_context.builders.features, m_context.diagnostics);
                }
                else
                {
                    walk(concrete.expression, [&](const runir::kr::features::ast::FeatureName& name) { build(name.name); });
                    return runir::kr::features::named_feature(runir::kr::features::build_feature(concrete.expression, m_context),
                                                              concrete.symbol.text,
                                                              m_context.repository,
                                                              m_context.builders.features)
                        .index();
                }
            },
            declaration->second->get());
        m_stack.pop_back();
        m_names->features.emplace(reference.text, feature);
    }

    /// The :datalog section, after the features its rules read; `reference` locates its errors.
    void build_section(const ast::Identifier& reference)
    {
        if (m_section_built)
            return;
        if (m_section_depth)
            m_context.diagnostics.throw_at(
                reference,
                runir::kr::InvalidExpressionError("Head " + reference.text + ": a Datalog rule reads a feature that reads the program's heads; define that feature as a rule."));
        m_section_depth = m_stack.size();
        for (const auto& name : m_section->read_names())
        {
            auto identifier = reference;
            identifier.text = name;
            build(identifier);
        }
        m_section->build(*m_names, m_context.repository, m_context.builders, reference);
        m_section_depth.reset();
        m_section_built = true;
    }
};

ModuleView lower_module(const ast::Module& ast,
                        tyr::formalism::DomainView domain,
                        Repository& repository,
                        ParserBuilders& builders,
                        ygg::diagnostics::DiagnosticContext& diagnostics,
                        const urd::Store<urd::map<std::string, urd::index<policy::ModuleSymbol>>, urd::stable_refs>& module_symbols,
                        const Signatures* signatures)
{
    validate_module_declarations(ast, diagnostics);
    auto& features_repository = repository.get<runir::kr::features::Repository>();
    auto names = runir::kr::features::Names {};
    auto registers = ModuleRegisters {};
    auto language_builders = runir::kr::features::LanguageBuilders {};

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

    auto relation_argument = static_cast<ygg::uint_t>(0);
    auto boolean_argument = static_cast<ygg::uint_t>(0);
    auto numerical_argument = static_cast<ygg::uint_t>(0);
    for (const auto& argument : ast.arguments)
        append_argument(repository, *builders.indexicals, *data, names, language_builders.features, argument, relation_argument, boolean_argument, numerical_argument);

    auto next_register = static_cast<ygg::uint_t>(0);
    for (const auto& reg : ast.registers)
    {
        auto reg_data = runir::kr::indexicals::checkout<runir::kr::indexicals::Register>(*builders.indexicals);
        reg_data->name = reg.symbol.text;
        reg_data->arity = reg.arity;
        reg_data->identifier = runir::kr::features::RegisterIdentifier(next_register++);
        const auto interned = features_repository.get<runir::kr::indexicals::Repository>().insert(*reg_data, *builders.indexicals).first;
        urd::append(data->registers, interned);
        registers.indices.emplace(reg.symbol.text, interned.index());
        registers.arities.emplace(reg.symbol.text, reg.arity);
        names.registers.push_back(
            { reg.symbol.text, runir::kr::indexicals::adaptors::intern_feature<runir::kr::features::RelationTag>(interned.index(), features_repository, language_builders.features).index() });
    }

    for (const auto& state : ast.memory_states)
        urd::append(data->memory_states, repository.view(memory_states.at(state.value.text)));
    if (ast.datalog && !ast.datalog->empty())
        data->datalog = diagnostics.source(ast.datalog->front(), ast.datalog->back());

    auto features = ModuleFeatures {};
    // The heads that features read are the program's outputs; the others are evaluated only as far as those need.
    auto read_heads = urd::Store<urd::set<std::string>, urd::sorted>();
    walk(ast.features, [&]<runir::kr::features::FeatureTag Category>(const ast::HeadFeature<Category>& feature) { read_heads.insert(feature.head.text); });
    auto section = runir::kr::parser::datalog::DatalogSection(ast.datalog ? &*ast.datalog : nullptr, std::move(read_heads), domain, diagnostics);
    // Features may name each other and read Datalog heads, in any order.
    FeatureOrder(ast, section, AstContext { domain, diagnostics, features_repository, names, language_builders }, names).build_all(ast);
    for (const auto& feature : ast.features)
        boost::apply_visitor([&](const auto& concrete)
                             { append_feature(repository, *data, concrete.symbol.text, names.features.at(concrete.symbol.text), features); },
                             feature.get());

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
                                   registers,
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
    auto policy_builder = runir::kr::policy::Builder {};
    auto indexicals_builder = runir::kr::indexicals::Builder {};
    auto builders = ParserBuilders { &policy_builder, &indexicals_builder };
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

    auto policy_builder = runir::kr::policy::Builder {};
    auto indexicals_builder = runir::kr::indexicals::Builder {};
    auto builders = ParserBuilders { &policy_builder, &indexicals_builder };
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

    auto policy_builder = runir::kr::policy::Builder {};
    auto indexicals_builder = runir::kr::indexicals::Builder {};
    auto builders = ParserBuilders { &policy_builder, &indexicals_builder };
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
