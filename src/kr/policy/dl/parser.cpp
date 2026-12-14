// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/dl/parser.hpp"

#include "kr/parser/datalog.hpp"
#include "kr/parser/ext_constructors.hpp"
#include "kr/parser/observations.hpp"
#include "kr/parser/resolution.hpp"
#include "runir/kr/dl/canonicalization.hpp"
#include "runir/kr/dl/grammar/ast/ast.hpp"
#include "runir/kr/dl/grammar/ast/ast_adapted.hpp"
#include "runir/kr/dl/grammar/parser/parser.hpp"
#include "runir/kr/dl/repository.hpp"
#include "runir/kr/errors.hpp"
#include "runir/kr/parser/diagnostics.hpp"
#include "runir/kr/policy/canonicalization.hpp"
#include "runir/kr/policy/dl/ast/ast_adapted.hpp"
#include "runir/kr/policy/dl/parser/parser.hpp"
#include "runir/kr/policy/repository.hpp"
#include "runir/kr/policy/xcondition_builder.hpp"
#include "runir/kr/policy/xeffect_builder.hpp"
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

namespace runir::kr::policy::dl
{
namespace
{
/// Collects the heads that q_head constructors name anywhere in a syntax tree.
struct HeadNames
{
    urd::Store<urd::set<std::string>, urd::sorted>* names;

    template<typename T>
    void operator()(const T& node) const
    {
        if constexpr (std::same_as<T, runir::kr::dl::grammar::ast::QueryHead>)
            names->insert(node.name.text);
        else if constexpr (requires { node.head.text; })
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

struct Builders
{
    runir::kr::dl::Builder* dl;
    runir::kr::policy::Builder* policy;
};

using runir::kr::parser::constructors::intern;
using runir::kr::parser::constructors::parse;
using runir::kr::parser::constructors::parse_constructor;

/// The projection (concept, role), b_nonempty or n_value of q_head over the head that a head feature names; q_head
/// checks the head's arity.
template<runir::kr::dl::CategoryTag Category>
auto parse_head_feature(const ast::HeadFeature<Category>& feature, tyr::formalism::DomainView domain, const ConstructorContext& context)
{
    namespace constructors = runir::kr::parser::constructors;
    const auto identifier = [&](std::string text)
    {
        auto result = runir::kr::dl::grammar::ast::Identifier {};
        static_cast<boost::spirit::x3::position_tagged&>(result) = feature.head;
        result.text = std::move(text);
        return result;
    };
    auto head = runir::kr::dl::grammar::ast::QueryHead {};
    static_cast<boost::spirit::x3::position_tagged&>(head) = feature.head;
    head.name = identifier(feature.head.text);
    if constexpr (std::same_as<Category, runir::kr::dl::ConceptTag> || std::same_as<Category, runir::kr::dl::RoleTag>)
    {
        head.columns.push_back(identifier("x"));
        if constexpr (std::same_as<Category, runir::kr::dl::RoleTag>)
            head.columns.push_back(identifier("y"));
        auto query = parse(head, domain, context);
        auto data = constructors::checkout<runir::kr::dl::QueryProjection<Category>>(context);
        constructors::take(data->operand, std::move(query));
        data->columns = constructors::parse_columns(head.columns, context);
        return constructors::intern_constructor<Category>(context, constructors::intern(context, *data).index());
    }
    else
    {
        using Entity = std::conditional_t<std::same_as<Category, runir::kr::dl::BooleanTag>,
                                          runir::kr::dl::Boolean<runir::kr::dl::SemanticFamily, runir::kr::dl::NonemptyTag>,
                                          runir::kr::dl::Numerical<runir::kr::dl::SemanticFamily, runir::kr::dl::ValueTag>>;
        if constexpr (std::same_as<Category, runir::kr::dl::NumericalTag>)
            head.columns.push_back(identifier("value"));
        auto query = parse(head, domain, context);
        auto data = constructors::checkout<Entity>(context);
        constructors::take(data->operand, std::move(query));
        return constructors::intern_constructor<Category>(context, constructors::intern(context, *data).index());
    }
}

template<typename T>
auto intern(Repository& repository, runir::kr::policy::Builder& builder, urd::builder<T, Repository>& built)
{ return repository.insert(built, builder).first; }

template<typename T>
struct AstCategory
{
};

template<runir::kr::dl::CategoryTag Category>
struct AstCategory<ast::Argument<Category>>
{
    using Type = Category;
};

template<runir::kr::dl::CategoryTag Category>
struct AstCategory<ast::Register<Category>>
{
    using Type = Category;
};

template<runir::kr::dl::CategoryTag Category>
struct AstCategory<ast::Feature<Category>>
{
    using Type = Category;
};

template<runir::kr::dl::CategoryTag Category>
struct AstCategory<ast::HeadFeature<Category>>
{
    using Type = Category;
};

template<>
struct AstCategory<ast::QueryFeature>
{
    using Type = runir::kr::policy::dl::QueryFeature;
};

template<runir::kr::dl::CategoryTag Category>
struct AstCategory<ast::LoadRule<Category>>
{
    using Type = Category;
    using Kind = LoadTag<Category>;
};

template<runir::kr::dl::CategoryTag Category>
struct AstCategory<ast::ChooseRule<Category>>
{
    using Type = Category;
    using Kind = ChooseTag<Category>;
};

template<typename T>
using AstCategoryT = typename AstCategory<std::remove_cvref_t<T>>::Type;

template<runir::kr::dl::CategoryTag Category>
auto intern_argument(Repository& repository, runir::kr::dl::Builder& builder, const ast::Argument<Category>& argument, ygg::uint_t identifier)
{
    auto data = runir::kr::dl::checkout<runir::kr::dl::Argument<Category>>(builder);
    data->name = argument.symbol.text;
    data->identifier = runir::kr::dl::ArgumentIdentifier<Category>(identifier);
    return repository.get<runir::kr::dl::ConstructorRepository>().insert(*data, builder).first;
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

template<runir::kr::dl::CategoryTag Category>
void increment(SignatureCounts& counts)
{
    if constexpr (std::same_as<Category, runir::kr::dl::ConceptTag>)
        ++counts.concepts;
    else if constexpr (std::same_as<Category, runir::kr::dl::RoleTag>)
        ++counts.roles;
    else if constexpr (std::same_as<Category, runir::kr::dl::BooleanTag>)
        ++counts.booleans;
    else if constexpr (std::same_as<Category, runir::kr::dl::NumericalTag>)
        ++counts.numericals;
}

SignatureCounts signature_counts(const ast::Module& module_)
{
    auto result = SignatureCounts {};
    for (const auto& argument : module_.arguments)
        boost::apply_visitor([&]<typename Concrete>(const Concrete&) { increment<AstCategoryT<Concrete>>(result); }, argument.get());
    return result;
}

template<runir::kr::dl::CategoryTag Category>
void validate_unique_names(const urd::Store<urd::sequence<ast::Register<Category>>>& declarations,
                           const char* kind,
                           const runir::kr::parser::DiagnosticContext& diagnostics)
{
    auto names = urd::Store<urd::set<std::string>, urd::stable_refs> {};
    for (const auto& declaration : declarations)
        if (!names.emplace(declaration.symbol.text).second)
            diagnostics.throw_at(declaration.symbol, runir::kr::DuplicateDefinitionError(std::string(kind) + " register", declaration.symbol.text));
}

template<runir::kr::dl::CategoryTag Category>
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

void validate_module_declarations(const ast::Module& module_, const runir::kr::parser::DiagnosticContext& diagnostics)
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
                if constexpr (std::same_as<Category, runir::kr::dl::ConceptTag>)
                    add_argument(concept_arguments, concrete.symbol, "concept");
                else if constexpr (std::same_as<Category, runir::kr::dl::RoleTag>)
                    add_argument(role_arguments, concrete.symbol, "role");
                else if constexpr (std::same_as<Category, runir::kr::dl::BooleanTag>)
                    add_argument(boolean_arguments, concrete.symbol, "boolean");
                else if constexpr (std::same_as<Category, runir::kr::dl::NumericalTag>)
                    add_argument(numerical_arguments, concrete.symbol, "numerical");
            },
            argument.get());
    }

    validate_unique_names(collect_registers<runir::kr::dl::ConceptTag>(module_.registers), "concept", diagnostics);
    validate_unique_names(collect_registers<runir::kr::dl::RoleTag>(module_.registers), "role", diagnostics);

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
                     runir::kr::dl::Builder& builder,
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
            if constexpr (std::same_as<Category, runir::kr::dl::ConceptTag>)
            {
                const auto interned = intern_argument<Category>(repository, builder, concrete, concept_identifier++);
                const auto index = interned.index();
                urd::append(data.concept_arguments, interned);
                references.concept_arguments.by_name.emplace(concrete.symbol.text, index);
                references.concept_arguments.by_identifier.push_back(index);
            }
            else if constexpr (std::same_as<Category, runir::kr::dl::RoleTag>)
            {
                const auto interned = intern_argument<Category>(repository, builder, concrete, role_identifier++);
                const auto index = interned.index();
                urd::append(data.role_arguments, interned);
                references.role_arguments.by_name.emplace(concrete.symbol.text, index);
                references.role_arguments.by_identifier.push_back(index);
            }
            else if constexpr (std::same_as<Category, runir::kr::dl::BooleanTag>)
            {
                const auto interned = intern_argument<Category>(repository, builder, concrete, boolean_identifier++);
                const auto index = interned.index();
                urd::append(data.boolean_arguments, interned);
                references.boolean_arguments.by_name.emplace(concrete.symbol.text, index);
                references.boolean_arguments.by_identifier.push_back(index);
            }
            else if constexpr (std::same_as<Category, runir::kr::dl::NumericalTag>)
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

template<typename FeatureTag, typename Expression>
auto intern_dl_feature(Repository& repository, runir::kr::policy::Builder& builder, urd::index<Expression> constructor, const std::string& symbol)
{
    auto concrete_data = runir::kr::policy::checkout<runir::kr::policy::ConcreteFeature<FeatureTag>>(builder);
    concrete_data->feature = repository.get<runir::kr::dl::ConstructorRepository>().view(constructor);
    concrete_data->symbol = symbol;
    const auto concrete = intern(repository, builder, *concrete_data);
    auto feature_data = runir::kr::policy::checkout<runir::kr::policy::Feature<FeatureTag>>(builder);
    urd::assign(feature_data->variant, concrete);
    return intern(repository, builder, *feature_data);
}

template<runir::kr::dl::CategoryTag Category, typename FeatureAst>
void append_feature(
    Repository& repository,
    Builders& builders,
    urd::builder<Module, Repository>& module_data,
    const FeatureAst& feature,
    urd::index<runir::kr::dl::Constructor<Category>> constructor,
    urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::ConceptTag>>>, urd::stable_refs>&
        concept_features,
    urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::RoleTag>>>, urd::stable_refs>& role_features,
    urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::BooleanTag>>>, urd::stable_refs>&
        boolean_features,
    urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::NumericalTag>>>, urd::stable_refs>&
        numerical_features)
{
    if constexpr (std::same_as<Category, runir::kr::dl::ConceptTag>)
    {
        const auto view = intern_dl_feature<runir::kr::dl::ConceptTag>(repository, *builders.policy, constructor, feature.symbol.text);
        concept_features.emplace(feature.symbol.text, view.index());
        urd::append(module_data.concept_features, view);
    }
    else if constexpr (std::same_as<Category, runir::kr::dl::RoleTag>)
    {
        const auto view = intern_dl_feature<runir::kr::dl::RoleTag>(repository, *builders.policy, constructor, feature.symbol.text);
        role_features.emplace(feature.symbol.text, view.index());
        urd::append(module_data.role_features, view);
    }
    else if constexpr (std::same_as<Category, runir::kr::dl::BooleanTag>)
    {
        const auto view = intern_dl_feature<runir::kr::dl::BooleanTag>(repository, *builders.policy, constructor, feature.symbol.text);
        boolean_features.emplace(feature.symbol.text, view.index());
        urd::append(module_data.boolean_features, view);
    }
    else if constexpr (std::same_as<Category, runir::kr::dl::NumericalTag>)
    {
        const auto view = intern_dl_feature<runir::kr::dl::NumericalTag>(repository, *builders.policy, constructor, feature.symbol.text);
        numerical_features.emplace(feature.symbol.text, view.index());
        urd::append(module_data.numerical_features, view);
    }
}

using runir::kr::parser::observations::append_conditions;
using runir::kr::parser::observations::append_effects;
using runir::kr::parser::observations::require_feature;

auto parse_do_argument(const ast::SymbolExpression& expression,
                       const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::ConceptTag>>>,
                                        urd::stable_refs>& concept_features,
                       const runir::kr::parser::DiagnosticContext& diagnostics)
{ return require_feature(concept_features, expression.symbol, diagnostics); }

auto parse_call_argument(
    Repository& repository,
    const ast::SymbolExpression& expression,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::ConceptTag>>>, urd::stable_refs>&
        concept_features,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::RoleTag>>>, urd::stable_refs>&
        role_features,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::BooleanTag>>>, urd::stable_refs>&
        boolean_features,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::NumericalTag>>>, urd::stable_refs>&
        numerical_features,
    const runir::kr::parser::DiagnosticContext& diagnostics)
    -> urd::child_variant<boost::mp11::mp_transform_q<boost::mp11::mp_bind_front<runir::kr::policy::Feature>, runir::kr::dl::CategoryTags>,
                          Repository>
{
    const auto& name = expression.symbol.text;
    auto matches = 0;
    auto result = urd::child_variant<
        boost::mp11::mp_transform_q<boost::mp11::mp_bind_front<runir::kr::policy::Feature>, runir::kr::dl::CategoryTags>,
        Repository> {};
    if (const auto it = concept_features.find(name); it != concept_features.end())
    {
        urd::assign(result, repository.view(it->second));
        ++matches;
    }
    if (const auto it = role_features.find(name); it != role_features.end())
    {
        urd::assign(result, repository.view(it->second));
        ++matches;
    }
    if (const auto it = boolean_features.find(name); it != boolean_features.end())
    {
        urd::assign(result, repository.view(it->second));
        ++matches;
    }
    if (const auto it = numerical_features.find(name); it != numerical_features.end())
    {
        urd::assign(result, repository.view(it->second));
        ++matches;
    }

    if (matches == 0)
        diagnostics.throw_at(expression.symbol, runir::kr::UndefinedSymbolError("call-rule argument feature", name));
    if (matches > 1)
        diagnostics.throw_at(expression.symbol, runir::kr::InvalidExpressionError("Ambiguous call-rule argument feature: " + name));
    return result;
}

struct FeatureSymbolSets
{
    urd::Store<urd::set<std::string>, urd::stable_refs> concepts;
    urd::Store<urd::set<std::string>, urd::stable_refs> roles;
    urd::Store<urd::set<std::string>, urd::stable_refs> booleans;
    urd::Store<urd::set<std::string>, urd::stable_refs> numericals;
};

FeatureSymbolSets feature_symbols(const ast::Module& module_)
{
    auto result = FeatureSymbolSets {};
    for (const auto& feature : module_.features)
    {
        boost::apply_visitor(
            [&]<typename Concrete>(const Concrete& concrete)
            {
                using Category = AstCategoryT<Concrete>;
                if constexpr (std::same_as<Category, runir::kr::dl::ConceptTag>)
                    result.concepts.emplace(concrete.symbol.text);
                else if constexpr (std::same_as<Category, runir::kr::dl::RoleTag>)
                    result.roles.emplace(concrete.symbol.text);
                else if constexpr (std::same_as<Category, runir::kr::dl::BooleanTag>)
                    result.booleans.emplace(concrete.symbol.text);
                else if constexpr (std::same_as<Category, runir::kr::dl::NumericalTag>)
                    result.numericals.emplace(concrete.symbol.text);
            },
            feature.get());
    }
    return result;
}

void increment_signature_count(SignatureCounts& counts,
                               const FeatureSymbolSets& features,
                               const ast::Identifier& symbol,
                               const runir::kr::parser::DiagnosticContext& diagnostics)
{
    auto matches = 0;
    if (features.concepts.contains(symbol.text))
    {
        ++counts.concepts;
        ++matches;
    }
    if (features.roles.contains(symbol.text))
    {
        ++counts.roles;
        ++matches;
    }
    if (features.booleans.contains(symbol.text))
    {
        ++counts.booleans;
        ++matches;
    }
    if (features.numericals.contains(symbol.text))
    {
        ++counts.numericals;
        ++matches;
    }
    if (matches == 0)
        diagnostics.throw_at(symbol, runir::kr::UndefinedSymbolError("call-rule argument feature", symbol.text));
    if (matches > 1)
        diagnostics.throw_at(symbol, runir::kr::InvalidExpressionError("Ambiguous call-rule argument feature: " + symbol.text));
}

SignatureCounts
call_argument_signature_counts(const ast::CallRule& rule, const FeatureSymbolSets& features, const runir::kr::parser::DiagnosticContext& diagnostics)
{
    auto result = SignatureCounts {};
    for (const auto& argument : rule.arguments)
        increment_signature_count(result, features, argument.symbol, diagnostics);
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
                          const runir::kr::parser::DiagnosticContext& diagnostics)
{
    const auto it = memory_states.find(name.text);
    if (it == memory_states.end())
        diagnostics.throw_at(name, runir::kr::UndefinedSymbolError("memory state", name.text));
    return it->second;
}

template<typename RegisterMap>
auto require_register(const RegisterMap& registers, const ast::Identifier& name, const runir::kr::parser::DiagnosticContext& diagnostics)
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

void validate_do_action(tyr::formalism::DomainView domain, const ast::DoRule& rule, const runir::kr::parser::DiagnosticContext& diagnostics)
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
                         const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::ConceptTag>>>,
                                          urd::stable_refs>& concept_features,
                         const runir::kr::parser::DiagnosticContext& diagnostics,
                         urd::builder<Rule<DoTag>, Repository>& data)
{
    data.arguments.reserve(rule.arguments.size());
    for (const auto& argument : rule.arguments)
        urd::append(data.arguments, repository.view(parse_do_argument(argument, concept_features, diagnostics)));
}

/// A concept rule: its action (by name, of its arity), its argument names, its x-conditions and x-effects. A function of its
/// own, not inline in parse_rule's visitor: clang 18 crashes on generic lambdas nested there.
auto parse_crule(Repository& repository,
                 runir::kr::policy::Builder& builder,
                 const ast::Crule& rule,
                 urd::index<policy::MemoryState> source,
                 urd::index<policy::MemoryState> target,
                 tyr::formalism::DomainView domain,
                 const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::ConceptTag>>>, urd::stable_refs>& concept_features,
                 const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::BooleanTag>>>,
                                  urd::stable_refs>& boolean_features,
                 const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::NumericalTag>>>,
                                  urd::stable_refs>& numerical_features,
                 const ModuleReferences& references,
                 const std::string& symbol,
                 runir::kr::parser::DiagnosticContext& diagnostics)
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
    append_conditions(repository, builder, rule.conditions, boolean_features, numerical_features, diagnostics, data->conditions);
    append_effects(repository, builder, rule.effects, boolean_features, numerical_features, diagnostics, data->effects);
    /// The action's argument names: a name's position is its argument's.
    auto arguments = urd::Store<urd::set<std::string>, urd::positional>(urd::layer { 0 });
    for (const auto& argument : rule.arguments)
    {
        if (!arguments.insert(argument.text).second)
            diagnostics.throw_at(argument, runir::kr::DuplicateDefinitionError("action argument", argument.text));
        data->argument_names.emplace_back(argument.text);
    }
    const auto object = [&](const ast::Object& written)
        -> std::variant<ArgumentPosition, urd::child<runir::kr::dl::Register<runir::kr::dl::ConceptTag>, runir::kr::dl::ConstructorRepository>>
    {
        if (const auto* argument = boost::get<ast::ArgumentObject>(&written.get()))
        {
            const auto found = arguments.find(argument->name.text);
            if (found == arguments.end())
                diagnostics.throw_at(argument->name, runir::kr::UndefinedSymbolError("action argument", argument->name.text));
            return ArgumentPosition { static_cast<ygg::uint_t>(arguments.position(found)) };
        }
        const auto& register_ = boost::get<ast::RegisterObject>(written.get());
        return urd::child<runir::kr::dl::Register<runir::kr::dl::ConceptTag>, runir::kr::dl::ConstructorRepository>(
            require_register(references.concept_registers.by_name, register_.name, diagnostics));
    };
    for (const auto& condition : rule.xconditions)
    {
        auto value = runir::kr::policy::checkout<XCondition>(builder);
        value->operation = condition.belongs ? ConditionOperation::BELONGS : ConditionOperation::NOT_BELONGS;
        value->object = object(condition.object);
        value->feature = repository.view(require_feature(concept_features, condition.feature, diagnostics));
        urd::append(data->xconditions, intern(repository, builder, *value));
    }
    for (const auto& effect : rule.xeffects)
    {
        auto value = runir::kr::policy::checkout<XEffect>(builder);
        value->operation = effect.enter ? EffectOperation::ENTER : EffectOperation::EXIT;
        value->object = object(effect.object);
        value->feature = repository.view(require_feature(concept_features, effect.feature, diagnostics));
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
    const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::ConceptTag>>>, urd::stable_refs>&
        concept_features,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::RoleTag>>>, urd::stable_refs>&
        role_features,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::BooleanTag>>>, urd::stable_refs>&
        boolean_features,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::NumericalTag>>>, urd::stable_refs>&
        numerical_features,
    const ModuleReferences& references,
    const std::string& symbol,
    runir::kr::parser::DiagnosticContext& diagnostics)
{
    using Category = RuleCategoryFor<Kind>;
    auto data = runir::kr::policy::checkout<Rule<Kind>>(builder);
    data->source = repository.view(source);
    data->target = repository.view(target);
    append_conditions(repository, builder, rule.conditions, boolean_features, numerical_features, diagnostics, data->conditions);
    append_effects(repository, builder, rule.effects, boolean_features, numerical_features, diagnostics, data->effects);
    if constexpr (std::same_as<Kind, ChooseTag<Category>>)
        for (const auto& term : rule.order)
        {
            auto value = checkout<OrderTerm>(builder);
            value->direction = term.direction;
            if (const auto it = boolean_features.find(term.feature.text); it != boolean_features.end())
                urd::assign(value->feature, repository.view(it->second));
            else if (const auto numerical_it = numerical_features.find(term.feature.text); numerical_it != numerical_features.end())
                urd::assign(value->feature, repository.view(numerical_it->second));
            else
                diagnostics.throw_at(term.feature, runir::kr::UndefinedSymbolError("Boolean or numerical ordering feature", term.feature.text));
            urd::append(data->order, repository.insert(*value, builder).first);
        }
    if constexpr (std::same_as<Category, runir::kr::dl::ConceptTag>)
    {
        data->feature = repository.view(require_feature(concept_features, rule.feature, diagnostics));
        data->slot =
            repository.get<runir::kr::dl::ConstructorRepository>().view(require_register(references.concept_registers.by_name, rule.slot, diagnostics));
    }
    else
    {
        data->feature = repository.view(require_feature(role_features, rule.feature, diagnostics));
        data->slot = repository.get<runir::kr::dl::ConstructorRepository>().view(require_register(references.role_registers.by_name, rule.slot, diagnostics));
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
    const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::ConceptTag>>>, urd::stable_refs>&
        concept_features,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::RoleTag>>>, urd::stable_refs>&
        role_features,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::BooleanTag>>>, urd::stable_refs>&
        boolean_features,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::NumericalTag>>>, urd::stable_refs>&
        numerical_features,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::policy::dl::QueryFeature>>>, urd::stable_refs>&
        query_features,
    const ModuleReferences& references,
    const std::string& symbol,
    runir::kr::parser::DiagnosticContext& diagnostics)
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
                                                concept_features,
                                                role_features,
                                                boolean_features,
                                                numerical_features,
                                                references,
                                                symbol,
                                                diagnostics);
            }
            else if constexpr (std::same_as<RuleAst, ast::PolicyRule>)
            {
                auto data = runir::kr::policy::checkout<Rule<PolicyTag>>(builder);
                data->source = repository.view(source);
                data->target = repository.view(*target);
                append_conditions(repository, builder, concrete.conditions, boolean_features, numerical_features, diagnostics, data->conditions);
                append_effects(repository, builder, concrete.effects, boolean_features, numerical_features, diagnostics, data->effects);
                return intern_rule_variant(repository, builder, *data, symbol);
            }
            else if constexpr (std::same_as<RuleAst, ast::ControlRule>)
            {
                auto data = runir::kr::policy::checkout<Rule<ControlTag>>(builder);
                data->source = repository.view(source);
                data->target = repository.view(*target);
                append_conditions(repository, builder, concrete.conditions, boolean_features, numerical_features, diagnostics, data->conditions);
                return intern_rule_variant(repository, builder, *data, symbol);
            }
            else if constexpr (std::same_as<RuleAst, ast::DoRule>)
            {
                validate_do_action(domain, concrete, diagnostics);
                auto data = runir::kr::policy::checkout<Rule<DoTag>>(builder);
                data->source = repository.view(source);
                data->target = repository.view(*target);
                data->action_name = concrete.action.text;
                append_conditions(repository, builder, concrete.conditions, boolean_features, numerical_features, diagnostics, data->conditions);
                append_effects(repository, builder, concrete.effects, boolean_features, numerical_features, diagnostics, data->effects);
                append_do_arguments(repository, concrete, concept_features, diagnostics, *data);
                return intern_rule_variant(repository, builder, *data, symbol);
            }
            else if constexpr (std::same_as<RuleAst, ast::ActionRule>)
            {
                const auto action = find_action(domain, concrete.action.text);
                if (!action)
                    diagnostics.throw_at(concrete.action,
                                         runir::kr::UndefinedSymbolError("action in domain '" + domain.name().str() + "'", concrete.action.text));
                const auto query_feature = require_feature(query_features, concrete.query_feature, diagnostics);
                const auto query_arity =
                    schema_of(std::visit([](auto concrete_query) { return concrete_query.feature(); }, urd::resolve(query_feature, repository).variant()))
                        .size();
                if (query_arity != action->arity())
                    diagnostics.throw_at(concrete.query_feature, runir::kr::ArityMismatchError("action " + concrete.action.text, action->arity(), query_arity));
                auto data = runir::kr::policy::checkout<Rule<ActionTag>>(builder);
                data->source = repository.view(source);
                data->target = repository.view(*target);
                data->action_name = concrete.action.text;
                data->query_feature = repository.view(query_feature);
                append_conditions(repository, builder, concrete.conditions, boolean_features, numerical_features, diagnostics, data->conditions);
                append_effects(repository, builder, concrete.effects, boolean_features, numerical_features, diagnostics, data->effects);
                return intern_rule_variant(repository, builder, *data, symbol);
            }
            else if constexpr (std::same_as<RuleAst, ast::CallRule>)
            {
                auto data = runir::kr::policy::checkout<Rule<CallTag>>(builder);
                data->source = repository.view(source);
                data->target = repository.view(*target);
                append_conditions(repository, builder, concrete.conditions, boolean_features, numerical_features, diagnostics, data->conditions);
                if (const auto callee = find_module(modules, concrete.callee.text))
                    data->callee = repository.view(*callee);
                else
                {
                    auto symbol_data = runir::kr::policy::checkout<policy::ModuleSymbol>(builder);
                    symbol_data->name = concrete.callee.text;
                    data->callee = intern(repository, builder, *symbol_data);
                }
                data->arguments.reserve(concrete.arguments.size());
                for (const auto& argument : concrete.arguments)
                    data->arguments.push_back(
                        parse_call_argument(repository, argument, concept_features, role_features, boolean_features, numerical_features, diagnostics));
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
                                   concept_features,
                                   boolean_features,
                                   numerical_features,
                                   references,
                                   symbol,
                                   diagnostics);
            }
            else if constexpr (std::same_as<RuleAst, ast::BacktrackRule>)
            {
                auto data = runir::kr::policy::checkout<Rule<BacktrackTag>>(builder);
                data->source = repository.view(source);
                append_conditions(repository, builder, concrete.conditions, boolean_features, numerical_features, diagnostics, data->conditions);
                return intern_rule_variant(repository, builder, *data, symbol);
            }
        },
        rule.get());
}

}  // namespace

namespace
{

runir::kr::dl::ConstructorView<runir::kr::dl::ConceptTag> parse_concept(const std::string& description,
                                                                        tyr::formalism::DomainView domain,
                                                                        runir::kr::dl::ConstructorRepository& repository,
                                                                        runir::kr::dl::Builder& builder,
                                                                        runir::kr::parser::DiagnosticContext& diagnostics,
                                                                        const ModuleReferences* references)
{
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = runir::kr::parser::ErrorHandlerType(description.cbegin(), description.cend(), diagnostic_output);
    auto scope = runir::kr::parser::DiagnosticContext::Scope(diagnostics, error_handler);
    auto result = runir::kr::dl::grammar::ast::ConceptConstructor {};
    runir::kr::dl::grammar::parser::parse_concept_ast(description, result, error_handler);
    return parse_constructor(result, domain, ConstructorContext { repository, builder, diagnostics, references });
}

runir::kr::dl::ConstructorView<runir::kr::dl::RoleTag> parse_role(const std::string& description,
                                                                  tyr::formalism::DomainView domain,
                                                                  runir::kr::dl::ConstructorRepository& repository,
                                                                  runir::kr::dl::Builder& builder,
                                                                  runir::kr::parser::DiagnosticContext& diagnostics,
                                                                  const ModuleReferences* references)
{
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = runir::kr::parser::ErrorHandlerType(description.cbegin(), description.cend(), diagnostic_output);
    auto scope = runir::kr::parser::DiagnosticContext::Scope(diagnostics, error_handler);
    auto result = runir::kr::dl::grammar::ast::RoleConstructor {};
    runir::kr::dl::grammar::parser::parse_role_ast(description, result, error_handler);
    return parse_constructor(result, domain, ConstructorContext { repository, builder, diagnostics, references });
}

runir::kr::dl::ConstructorView<runir::kr::dl::BooleanTag> parse_boolean(const std::string& description,
                                                                        tyr::formalism::DomainView domain,
                                                                        runir::kr::dl::ConstructorRepository& repository,
                                                                        runir::kr::dl::Builder& builder,
                                                                        runir::kr::parser::DiagnosticContext& diagnostics,
                                                                        const ModuleReferences* references)
{
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = runir::kr::parser::ErrorHandlerType(description.cbegin(), description.cend(), diagnostic_output);
    auto scope = runir::kr::parser::DiagnosticContext::Scope(diagnostics, error_handler);
    auto result = runir::kr::dl::grammar::ast::BooleanConstructor {};
    runir::kr::dl::grammar::parser::parse_boolean_ast(description, result, error_handler);
    return parse_constructor(result, domain, ConstructorContext { repository, builder, diagnostics, references });
}

runir::kr::dl::ConstructorView<runir::kr::dl::NumericalTag> parse_numerical(const std::string& description,
                                                                            tyr::formalism::DomainView domain,
                                                                            runir::kr::dl::ConstructorRepository& repository,
                                                                            runir::kr::dl::Builder& builder,
                                                                            runir::kr::parser::DiagnosticContext& diagnostics,
                                                                            const ModuleReferences* references)
{
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = runir::kr::parser::ErrorHandlerType(description.cbegin(), description.cend(), diagnostic_output);
    auto scope = runir::kr::parser::DiagnosticContext::Scope(diagnostics, error_handler);
    auto result = runir::kr::dl::grammar::ast::NumericalConstructor {};
    runir::kr::dl::grammar::parser::parse_numerical_ast(description, result, error_handler);
    return parse_constructor(result, domain, ConstructorContext { repository, builder, diagnostics, references });
}

}  // namespace

runir::kr::dl::ConstructorView<runir::kr::dl::ConceptTag>
parse_concept(const std::string& description, tyr::formalism::DomainView domain, runir::kr::dl::ConstructorRepository& repository)
{
    auto diagnostics = runir::kr::parser::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    return parse_concept(description, domain, repository, builder, diagnostics, nullptr);
}

runir::kr::dl::ConstructorView<runir::kr::dl::RoleTag>
parse_role(const std::string& description, tyr::formalism::DomainView domain, runir::kr::dl::ConstructorRepository& repository)
{
    auto diagnostics = runir::kr::parser::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    return parse_role(description, domain, repository, builder, diagnostics, nullptr);
}

runir::kr::dl::ConstructorView<runir::kr::dl::BooleanTag>
parse_boolean(const std::string& description, tyr::formalism::DomainView domain, runir::kr::dl::ConstructorRepository& repository)
{
    auto diagnostics = runir::kr::parser::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    return parse_boolean(description, domain, repository, builder, diagnostics, nullptr);
}

runir::kr::dl::ConstructorView<runir::kr::dl::NumericalTag>
parse_numerical(const std::string& description, tyr::formalism::DomainView domain, runir::kr::dl::ConstructorRepository& repository)
{
    auto diagnostics = runir::kr::parser::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    return parse_numerical(description, domain, repository, builder, diagnostics, nullptr);
}

namespace
{

/// The names a module declares, so standalone expressions can refer to its registers and arguments by name.
ModuleReferences module_references(ModuleView module)
{
    auto references = ModuleReferences {};
    const auto add = [](auto& table, auto views)
    {
        for (const auto view : views)
        {
            table.by_name.emplace(std::string(view.name()), view.index());
            table.by_identifier.push_back(view.index());
        }
    };
    add(references.concept_arguments, module.arguments<runir::kr::dl::ConceptTag>());
    add(references.role_arguments, module.arguments<runir::kr::dl::RoleTag>());
    add(references.boolean_arguments, module.arguments<runir::kr::dl::BooleanTag>());
    add(references.numerical_arguments, module.arguments<runir::kr::dl::NumericalTag>());
    add(references.concept_registers, module.registers<runir::kr::dl::ConceptTag>());
    add(references.role_registers, module.registers<runir::kr::dl::RoleTag>());
    return references;
}

}  // namespace

runir::kr::dl::ConstructorView<runir::kr::dl::ConceptTag>
parse_concept(const std::string& description, tyr::formalism::DomainView domain, ModuleView module, Repository& repository)
{
    auto diagnostics = runir::kr::parser::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    const auto references = module_references(module);
    return parse_concept(description, domain, repository.get<runir::kr::dl::ConstructorRepository>(), builder, diagnostics, &references);
}

runir::kr::dl::ConstructorView<runir::kr::dl::RoleTag>
parse_role(const std::string& description, tyr::formalism::DomainView domain, ModuleView module, Repository& repository)
{
    auto diagnostics = runir::kr::parser::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    const auto references = module_references(module);
    return parse_role(description, domain, repository.get<runir::kr::dl::ConstructorRepository>(), builder, diagnostics, &references);
}

runir::kr::dl::ConstructorView<runir::kr::dl::BooleanTag>
parse_boolean(const std::string& description, tyr::formalism::DomainView domain, ModuleView module, Repository& repository)
{
    auto diagnostics = runir::kr::parser::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    const auto references = module_references(module);
    return parse_boolean(description, domain, repository.get<runir::kr::dl::ConstructorRepository>(), builder, diagnostics, &references);
}

runir::kr::dl::ConstructorView<runir::kr::dl::NumericalTag>
parse_numerical(const std::string& description, tyr::formalism::DomainView domain, ModuleView module, Repository& repository)
{
    auto diagnostics = runir::kr::parser::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    const auto references = module_references(module);
    return parse_numerical(description, domain, repository.get<runir::kr::dl::ConstructorRepository>(), builder, diagnostics, &references);
}

namespace
{

ModuleView lower_module(const ast::Module& ast,
                        tyr::formalism::DomainView domain,
                        Repository& repository,
                        Builders& builders,
                        runir::kr::parser::DiagnosticContext& diagnostics,
                        const urd::Store<urd::map<std::string, urd::index<policy::ModuleSymbol>>, urd::stable_refs>& module_symbols)
{
    validate_module_declarations(ast, diagnostics);
    auto references = ModuleReferences {};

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
        append_argument(repository, *builders.dl, *data, references, argument, concept_argument, role_argument, boolean_argument, numerical_argument);

    auto concept_register = static_cast<ygg::uint_t>(0);
    auto role_register = static_cast<ygg::uint_t>(0);
    for (const auto& reg : ast.registers)
    {
        boost::apply_visitor(
            [&]<typename Concrete>(const Concrete& concrete)
            {
                using Category = AstCategoryT<Concrete>;
                if constexpr (std::same_as<Category, runir::kr::dl::ConceptTag>)
                {
                    auto reg_data = runir::kr::dl::checkout<runir::kr::dl::Register<Category>>(*builders.dl);
                    reg_data->name = concrete.symbol.text;
                    reg_data->identifier = runir::kr::dl::RegisterIdentifier<Category>(concept_register++);
                    const auto interned = repository.get<runir::kr::dl::ConstructorRepository>().insert(*reg_data, *builders.dl).first;
                    const auto index = interned.index();
                    urd::append(data->concept_registers, interned);
                    references.concept_registers.by_name.emplace(concrete.symbol.text, index);
                    references.concept_registers.by_identifier.push_back(index);
                }
                else if constexpr (std::same_as<Category, runir::kr::dl::RoleTag>)
                {
                    auto reg_data = runir::kr::dl::checkout<runir::kr::dl::Register<Category>>(*builders.dl);
                    reg_data->name = concrete.symbol.text;
                    reg_data->identifier = runir::kr::dl::RegisterIdentifier<Category>(role_register++);
                    const auto interned = repository.get<runir::kr::dl::ConstructorRepository>().insert(*reg_data, *builders.dl).first;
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

    auto concept_features =
        urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::ConceptTag>>>, urd::stable_refs> {};
    auto role_features =
        urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::RoleTag>>>, urd::stable_refs> {};
    auto boolean_features =
        urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::BooleanTag>>>, urd::stable_refs> {};
    auto numerical_features =
        urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::dl::NumericalTag>>>, urd::stable_refs> {};
    auto query_features =
        urd::Store<urd::map<std::string, urd::index<runir::kr::policy::Feature<runir::kr::policy::dl::QueryFeature>>>, urd::stable_refs> {};
    // Features may name each other and read Datalog heads, in any order; each is parsed at its first reference.
    auto resolver = runir::kr::parser::datalog::FeatureResolver(diagnostics);
    // The heads that features read are the program's outputs; the others are evaluated only as far as those need.
    auto read_heads = urd::Store<urd::set<std::string>, urd::sorted>();
    HeadNames { &read_heads }(ast.features);
    auto section = runir::kr::parser::datalog::DatalogSection(ast.datalog ? &*ast.datalog : nullptr,
                                                              std::move(read_heads),
                                                              domain,
                                                              repository.get<runir::kr::dl::ConstructorRepository>(),
                                                              *builders.dl,
                                                              resolver,
                                                              references,
                                                              diagnostics);
    references.features = &resolver;
    references.datalog = &section;
    const auto context = ConstructorContext { repository.get<runir::kr::dl::ConstructorRepository>(), *builders.dl, diagnostics, &references };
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
                                         return parse(concrete.expression, domain, context).index();
                                     else if constexpr (requires { concrete.head; })
                                         return parse_head_feature(concrete, domain, context).index();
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
                const auto resolved = *resolver.resolve(concrete.symbol);
                if constexpr (std::same_as<Concrete, ast::QueryFeature>)
                {
                    const auto query = std::get<urd::index<runir::kr::dl::Query<>>>(resolved);
                    const auto view = intern_dl_feature<runir::kr::policy::dl::QueryFeature>(repository, *builders.policy, query, concrete.symbol.text);
                    query_features.emplace(concrete.symbol.text, view.index());
                    urd::append(data->query_features, view);
                }
                else
                    append_feature(repository,
                                   builders,
                                   *data,
                                   concrete,
                                   std::get<urd::index<runir::kr::dl::Constructor<typename AstCategory<Concrete>::Type>>>(resolved),
                                   concept_features,
                                   role_features,
                                   boolean_features,
                                   numerical_features);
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
                                   concept_features,
                                   role_features,
                                   boolean_features,
                                   numerical_features,
                                   query_features,
                                   references,
                                   transition.symbol.text,
                                   diagnostics));
    }

    // A :reset-spo section makes the module indexical; its pairs are closed transitively and must stay acyclic.
    if (ast.reset_pairs)
    {
        data->indexical = true;
        auto ordered = urd::Store<urd::sequence<urd::index<runir::kr::policy::Feature<runir::kr::dl::ConceptTag>>>> {};
        for (const auto& [name, index] : concept_features)
            ordered.push_back(index);
        const auto width = ordered.size();
        const auto ordinal = [&](auto index) { return static_cast<std::size_t>(std::find(ordered.begin(), ordered.end(), index) - ordered.begin()); };
        using Successors = urd::Store<urd::set<std::size_t>, urd::dense>;
        auto closure = urd::Store<urd::sequence<Successors>>(width, Successors {});
        for (const auto& pair : *ast.reset_pairs)
            closure[ordinal(require_feature(concept_features, pair.before, diagnostics))].insert(
                ordinal(require_feature(concept_features, pair.after, diagnostics)));
        for (std::size_t middle = 0; middle < width; ++middle)
            for (std::size_t before = 0; before < width; ++before)
                if (closure[before].contains(middle))
                    closure[before] |= closure[middle];
        for (const auto& pair : *ast.reset_pairs)
            if (const auto before = ordinal(require_feature(concept_features, pair.before, diagnostics)); closure[before].contains(before))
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
void with_diagnostic_scope(runir::kr::parser::DiagnosticContext& diagnostics, const runir::kr::parser::ErrorHandlerType* error_handler, Function&& function)
{
    if (error_handler)
    {
        auto scope = runir::kr::parser::DiagnosticContext::Scope(diagnostics, *error_handler);
        std::forward<Function>(function)();
    }
    else
    {
        std::forward<Function>(function)();
    }
}

void validate_module_set(const urd::Store<urd::sequence<ast::Module>>& modules,
                         runir::kr::parser::DiagnosticContext& diagnostics,
                         const urd::Store<urd::sequence<runir::kr::parser::ErrorHandlerType>, urd::stable_refs>* error_handlers = nullptr)
{
    auto signatures_by_name = urd::Store<urd::map<std::string, SignatureCounts>, urd::stable_refs> {};
    auto feature_symbols_by_module = urd::Store<urd::map<std::string, FeatureSymbolSets>, urd::stable_refs> {};
    for (std::size_t i = 0; i < modules.size(); ++i)
    {
        const auto& module_ = modules[i];
        const auto* error_handler = error_handlers ? &(*error_handlers)[i] : nullptr;
        with_diagnostic_scope(diagnostics,
                              error_handler,
                              [&]
                              {
                                  if (!signatures_by_name.emplace(module_.name.text, signature_counts(module_)).second)
                                      diagnostics.throw_at(module_.name, runir::kr::DuplicateDefinitionError("module", module_.name.text));
                                  feature_symbols_by_module.emplace(module_.name.text, feature_symbols(module_));
                              });
    }

    for (std::size_t i = 0; i < modules.size(); ++i)
    {
        const auto& module_ = modules[i];
        const auto* error_handler = error_handlers ? &(*error_handlers)[i] : nullptr;
        with_diagnostic_scope(
            diagnostics,
            error_handler,
            [&]
            {
                const auto& caller_features = feature_symbols_by_module.at(module_.name.text);
                for (const auto& transition : module_.rule_entries)
                {
                    for (const auto& rule : transition.rules)
                    {
                        boost::apply_visitor(
                            [&]<typename RuleAst>(const RuleAst& concrete)
                            {
                                if constexpr (std::same_as<RuleAst, ast::CallRule>)
                                {
                                    const auto callee = signatures_by_name.find(concrete.callee.text);
                                    if (callee == signatures_by_name.end())
                                        diagnostics.throw_at(concrete.callee, runir::kr::UndefinedSymbolError("module", concrete.callee.text));

                                    const auto actual = call_argument_signature_counts(concrete, caller_features, diagnostics);
                                    if (actual != callee->second)
                                        diagnostics.throw_at(concrete,
                                                             runir::kr::InvalidExpressionError("Call from module " + module_.name.text + " to module "
                                                                                               + concrete.callee.text + " has argument signature "
                                                                                               + signature_text(actual) + "; expected "
                                                                                               + signature_text(callee->second)));
                                }
                            },
                            rule.get());
                    }
                }
            });
    }
}

void validate_program(const ast::Program& program, runir::kr::parser::DiagnosticContext& diagnostics)
{
    validate_module_set(program.modules, diagnostics);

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
}

}  // namespace

ModuleView parse_module(const std::string& description, tyr::formalism::DomainView domain, Repository& repository)
{
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = runir::kr::parser::ErrorHandlerType(description.cbegin(), description.cend(), diagnostic_output);
    auto diagnostics = runir::kr::parser::DiagnosticContext {};
    auto scope = runir::kr::parser::DiagnosticContext::Scope(diagnostics, error_handler);
    auto ast = runir::kr::policy::dl::ast::Module {};
    parser::parse_module_ast(description, ast, error_handler);
    auto dl_builder = runir::kr::dl::Builder {};
    auto policy_builder = runir::kr::policy::Builder {};
    auto builders = Builders { &dl_builder, &policy_builder };
    auto symbol_data = runir::kr::policy::checkout<policy::ModuleSymbol>(policy_builder);
    symbol_data->name = ast.name.text;
    auto module_symbols = urd::Store<urd::map<std::string, urd::index<policy::ModuleSymbol>>, urd::stable_refs> {
        { ast.name.text, intern(repository, policy_builder, *symbol_data).index() }
    };
    return lower_module(ast, domain, repository, builders, diagnostics, module_symbols);
}

ProgramView parse_program(const std::string& description, tyr::formalism::DomainView domain, Repository& repository)
{
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = runir::kr::parser::ErrorHandlerType(description.cbegin(), description.cend(), diagnostic_output);
    auto diagnostics = runir::kr::parser::DiagnosticContext {};
    auto scope = runir::kr::parser::DiagnosticContext::Scope(diagnostics, error_handler);
    auto ast = runir::kr::policy::dl::ast::Program {};
    parser::parse_program_ast(description, ast, error_handler);
    validate_program(ast, diagnostics);

    auto dl_builder = runir::kr::dl::Builder {};
    auto policy_builder = runir::kr::policy::Builder {};
    auto builders = Builders { &dl_builder, &policy_builder };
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
        auto view = lower_module(module_, domain, repository, builders, diagnostics, module_symbols);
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
    auto diagnostics = runir::kr::parser::DiagnosticContext {};
    auto error_handlers = urd::Store<urd::sequence<runir::kr::parser::ErrorHandlerType>, urd::stable_refs> {};

    for (std::size_t i = 0; i < descriptions.size(); ++i)
    {
        auto& error_handler = error_handlers.emplace_back(descriptions[i].cbegin(), descriptions[i].cend(), diagnostic_outputs[i]);
        auto scope = runir::kr::parser::DiagnosticContext::Scope(diagnostics, error_handler);
        parser::parse_module_ast(descriptions[i], asts[i], error_handler);
    }

    validate_module_set(asts, diagnostics, &error_handlers);

    auto dl_builder = runir::kr::dl::Builder {};
    auto policy_builder = runir::kr::policy::Builder {};
    auto builders = Builders { &dl_builder, &policy_builder };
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
        auto scope = runir::kr::parser::DiagnosticContext::Scope(diagnostics, error_handlers[i]);
        auto view = lower_module(asts[i], domain, repository, builders, diagnostics, module_symbols);
        result.push_back(view);
    }
    return result;
}

}  // namespace runir::kr::policy::dl
