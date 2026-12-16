// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/adaptors/syntax/parser.hpp"

#include "kr/parser/ext_constructors.hpp"
#include "runir/kr/description_logic/syntax/grammar/ast/ast.hpp"
#include "runir/kr/description_logic/syntax/grammar/parser.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/description_logic/adaptors/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/policy/syntax/module_view.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <sstream>
#include <string>
#include <yggdrasil/diagnostics/x3.hpp>

namespace runir::kr::description_logic::adaptors
{

using runir::kr::parser::constructors::parse_constructor;
using runir::kr::parser::ext_constructors::ConstructorContext;
using runir::kr::parser::ext_constructors::ModuleReferences;

namespace
{

runir::kr::description_logic::ConstructorView<runir::kr::description_logic::ConceptTag> parse_concept(const std::string& description,
                                                                        tyr::formalism::DomainView domain,
                                                                        runir::kr::description_logic::Repository& repository,
                                                                        runir::kr::description_logic::Builder& builder,
                                                                        ygg::diagnostics::DiagnosticContext& diagnostics,
                                                                        const ModuleReferences* references)
{
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(description.cbegin(), description.cend(), diagnostic_output);
    auto scope = ygg::diagnostics::DiagnosticContext::Scope(diagnostics, error_handler);
    auto result = runir::kr::description_logic::grammar::ast::ConceptConstructor {};
    runir::kr::description_logic::grammar::parser::parse_concept_ast(description, result, error_handler);
    return parse_constructor(result, domain, ConstructorContext { repository, builder, diagnostics, references });
}

runir::kr::description_logic::ConstructorView<runir::kr::description_logic::RoleTag> parse_role(const std::string& description,
                                                                  tyr::formalism::DomainView domain,
                                                                  runir::kr::description_logic::Repository& repository,
                                                                  runir::kr::description_logic::Builder& builder,
                                                                  ygg::diagnostics::DiagnosticContext& diagnostics,
                                                                  const ModuleReferences* references)
{
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(description.cbegin(), description.cend(), diagnostic_output);
    auto scope = ygg::diagnostics::DiagnosticContext::Scope(diagnostics, error_handler);
    auto result = runir::kr::description_logic::grammar::ast::RoleConstructor {};
    runir::kr::description_logic::grammar::parser::parse_role_ast(description, result, error_handler);
    return parse_constructor(result, domain, ConstructorContext { repository, builder, diagnostics, references });
}

}  // namespace

runir::kr::description_logic::ConstructorView<runir::kr::description_logic::ConceptTag>
parse_concept(const std::string& description, tyr::formalism::DomainView domain, runir::kr::description_logic::Repository& repository)
{
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto builder = runir::kr::description_logic::Builder {};
    return parse_concept(description, domain, repository, builder, diagnostics, nullptr);
}

runir::kr::description_logic::ConstructorView<runir::kr::description_logic::RoleTag>
parse_role(const std::string& description, tyr::formalism::DomainView domain, runir::kr::description_logic::Repository& repository)
{
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto builder = runir::kr::description_logic::Builder {};
    return parse_role(description, domain, repository, builder, diagnostics, nullptr);
}

namespace
{

/// The names a module declares, so standalone expressions can refer to its registers and arguments by name, and the
/// repository the features they are bound to are interned in.
ModuleReferences module_references(runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository, runir::kr::features::Builder& builder)
{
    auto references = ModuleReferences {};
    references.repository = &repository.get<runir::kr::features::Repository>();
    references.builder = &builder;
    const auto add = [](auto& table, auto views)
    {
        for (const auto view : views)
        {
            table.by_name.emplace(std::string(view.name()), view.index());
            table.by_identifier.push_back(view.index());
        }
    };
    add(references.concept_arguments, module.arguments<runir::kr::description_logic::ConceptTag>());
    add(references.role_arguments, module.arguments<runir::kr::description_logic::RoleTag>());
    add(references.boolean_arguments, module.arguments<runir::kr::description_logic::BooleanTag>());
    add(references.numerical_arguments, module.arguments<runir::kr::description_logic::NumericalTag>());
    add(references.concept_registers, module.registers<runir::kr::description_logic::ConceptTag>());
    add(references.role_registers, module.registers<runir::kr::description_logic::RoleTag>());
    return references;
}

}  // namespace

urd::index_view<runir::kr::features::Feature<runir::kr::features::RelationTag>, runir::kr::features::Repository>
parse_concept(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository)
{
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto builder = runir::kr::description_logic::Builder {};
    auto features_builder = runir::kr::features::Builder {};
    const auto references = module_references(module, repository, features_builder);
    return runir::kr::parser::ext_constructors::intern_feature<runir::kr::features::RelationTag>(
        parse_concept(description, domain, repository.get<runir::kr::features::Repository>().get<runir::kr::description_logic::Repository>(), builder, diagnostics, &references).index(),
        "",
        repository.get<runir::kr::features::Repository>(),
        features_builder);
}

urd::index_view<runir::kr::features::Feature<runir::kr::features::RelationTag>, runir::kr::features::Repository>
parse_role(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository)
{
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto builder = runir::kr::description_logic::Builder {};
    auto features_builder = runir::kr::features::Builder {};
    const auto references = module_references(module, repository, features_builder);
    return runir::kr::parser::ext_constructors::intern_feature<runir::kr::features::RelationTag>(
        parse_role(description, domain, repository.get<runir::kr::features::Repository>().get<runir::kr::description_logic::Repository>(), builder, diagnostics, &references).index(),
        "",
        repository.get<runir::kr::features::Repository>(),
        features_builder);
}

namespace
{

/// The anonymous feature over a Boolean or numerical expression in the scope of a module.
template<runir::kr::description_logic::BooleanOrNumericalTag Category, typename Parse>
urd::index_view<runir::kr::features::Feature<Category>, runir::kr::features::Repository>
parse_scalar_feature(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository, Parse&& parse_ast)
{
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto builder = runir::kr::description_logic::Builder {};
    auto features_builder = runir::kr::features::Builder {};
    const auto references = module_references(module, repository, features_builder);
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(description.cbegin(), description.cend(), diagnostic_output);
    auto scope = ygg::diagnostics::DiagnosticContext::Scope(diagnostics, error_handler);
    auto result = runir::kr::description_logic::grammar::ast::Constructor<Category> {};
    parse_ast(description, result, error_handler);
    const auto context = ConstructorContext { repository.get<runir::kr::features::Repository>().get<runir::kr::description_logic::Repository>(), builder, diagnostics, &references };
    return repository.view(runir::kr::parser::ext_constructors::parse_feature(result, domain, context));
}

}  // namespace

urd::index_view<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>
parse_boolean(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository)
{
    return parse_scalar_feature<runir::kr::description_logic::BooleanTag>(
        description,
        domain,
        module,
        repository,
        [](const std::string& text, auto& result, auto& error_handler) { runir::kr::description_logic::grammar::parser::parse_boolean_ast(text, result, error_handler); });
}

urd::index_view<runir::kr::features::Feature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>
parse_numerical(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository)
{
    return parse_scalar_feature<runir::kr::description_logic::NumericalTag>(
        description,
        domain,
        module,
        repository,
        [](const std::string& text, auto& result, auto& error_handler) { runir::kr::description_logic::grammar::parser::parse_numerical_ast(text, result, error_handler); });
}

}  // namespace runir::kr::description_logic::adaptors
