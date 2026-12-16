// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/outputs/syntax/parser.hpp"

#include "kr/description_logic/outputs/syntax/ast_builder.hpp"
#include "kr/features/syntax/ast_builder.hpp"
#include "kr/indexicals/outputs/syntax/ast_builder.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_view.hpp"
#include "runir/kr/description_logic/inputs/syntax/inputs.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/errors.hpp"
#include "runir/kr/features/syntax/arity.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/parser/parser.hpp"
#include "runir/kr/policy/syntax/module_view.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <sstream>
#include <string>
#include <yggdrasil/diagnostics/x3.hpp>

namespace runir::kr::description_logic::outputs
{
namespace
{
using runir::kr::features::AstContext;
using runir::kr::features::Names;

/// Parses `description` as an expression of Category and builds it with `build`, its names those of `names`.
template<runir::kr::features::FeatureTag Category, typename Build>
auto parse(const std::string& description, tyr::formalism::DomainView domain, runir::kr::features::Repository& repository, const Names& names, Build&& build)
{
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(description.cbegin(), description.cend(), diagnostic_output);
    auto scope = ygg::diagnostics::DiagnosticContext::Scope(diagnostics, error_handler);
    auto result = runir::kr::features::ast::Expression<Category> {};
    runir::kr::features::parser::parse_ast(description, result, error_handler);
    auto builders = runir::kr::features::LanguageBuilders {};
    return build(result, AstContext { domain, diagnostics, repository, names, builders });
}

/// The registers and arguments a module declares, so that an expression can name them.
Names module_names(runir::kr::policy::ModuleView module, runir::kr::features::Repository& repository)
{
    auto names = Names {};
    auto builder = runir::kr::features::Builder {};
    const auto add = [&]<runir::kr::features::FeatureTag FeatureTag>(runir::kr::features::Declarations<FeatureTag>& declarations, auto views)
    {
        for (const auto view : views)
            declarations.push_back({ std::string(view.name()), runir::kr::indexicals::outputs::intern_feature<FeatureTag>(view.index(), repository, builder).index() });
    };
    add(names.relation_arguments, module.arguments<runir::kr::features::RelationTag>());
    add(names.boolean_arguments, module.arguments<runir::kr::features::BooleanTag>());
    add(names.numerical_arguments, module.arguments<runir::kr::features::NumericalTag>());
    add(names.registers, module.registers());
    return names;
}

/// The anonymous feature of Category over an expression in the scope of a module; a concept or a role is a relation
/// feature of arity 1 or 2.
template<runir::kr::features::FeatureTag Category>
runir::kr::features::FeatureView<Category>
parse_feature(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository, std::size_t arity = 0)
{
    auto& features = repository.get<runir::kr::features::Repository>();
    return parse<Category>(description,
                           domain,
                           features,
                           module_names(module, features),
                           [&](const auto& node, const AstContext& context)
                           {
                               const auto result = runir::kr::features::build_feature(node, context);
                               if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
                                   if (const auto actual = runir::kr::features::arity(result); actual != arity)
                                       context.diagnostics.throw_at(node,
                                                                    runir::kr::InvalidExpressionError("Expected a relation of arity " + std::to_string(arity) + ", not "
                                                                                                      + std::to_string(actual) + "."));
                               return result;
                           });
}

template<ConceptOrRoleTag Category>
ConstructorView<Category> parse_constructor(const std::string& description, tyr::formalism::DomainView domain, runir::kr::features::Repository& repository)
{
    return parse<runir::kr::features::RelationTag>(description,
                                                   domain,
                                                   repository,
                                                   Names {},
                                                   [](const auto& node, const AstContext& context)
                                                   {
                                                       const auto result = build_expression<Category>(node, context);
                                                       // Standalone, an expression is description logic only: an operand of another language is an input.
                                                       runir::kr::description_logic::inputs::for_each_input(
                                                           result,
                                                           [&](const auto&)
                                                           {
                                                               context.diagnostics.throw_at(node,
                                                                                            runir::kr::InvalidExpressionError(
                                                                                                "A standalone DL expression reads only concepts and roles, not features of other languages."));
                                                           });
                                                       return result;
                                                   });
}

}  // namespace

ConstructorView<ConceptTag> parse_concept(const std::string& description, tyr::formalism::DomainView domain, runir::kr::features::Repository& repository)
{ return parse_constructor<ConceptTag>(description, domain, repository); }

ConstructorView<RoleTag> parse_role(const std::string& description, tyr::formalism::DomainView domain, runir::kr::features::Repository& repository)
{ return parse_constructor<RoleTag>(description, domain, repository); }

urd::index_view<runir::kr::features::Feature<runir::kr::features::RelationTag>, runir::kr::features::Repository>
parse_concept(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository)
{ return parse_feature<runir::kr::features::RelationTag>(description, domain, module, repository, 1); }

urd::index_view<runir::kr::features::Feature<runir::kr::features::RelationTag>, runir::kr::features::Repository>
parse_role(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository)
{ return parse_feature<runir::kr::features::RelationTag>(description, domain, module, repository, 2); }

urd::index_view<runir::kr::features::Feature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>
parse_boolean(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository)
{ return parse_feature<runir::kr::features::BooleanTag>(description, domain, module, repository); }

urd::index_view<runir::kr::features::Feature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>
parse_numerical(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository)
{ return parse_feature<runir::kr::features::NumericalTag>(description, domain, module, repository); }

}  // namespace runir::kr::description_logic::outputs
