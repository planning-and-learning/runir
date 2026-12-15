// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/features/dl/syntax/parser.hpp"

#include "kr/parser/ext_constructors.hpp"
#include "runir/kr/dl/syntax/grammar/ast/ast.hpp"
#include "runir/kr/dl/syntax/grammar/parser.hpp"
#include "runir/kr/dl/syntax/repository.hpp"
#include "runir/kr/policy/syntax/module_view.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <sstream>
#include <string>
#include <yggdrasil/diagnostics/x3.hpp>

namespace runir::kr::features::dl
{

using runir::kr::parser::constructors::parse_constructor;
using runir::kr::parser::ext_constructors::ConstructorContext;
using runir::kr::parser::ext_constructors::ModuleReferences;

namespace
{

runir::kr::dl::ConstructorView<runir::kr::dl::ConceptTag> parse_concept(const std::string& description,
                                                                        tyr::formalism::DomainView domain,
                                                                        runir::kr::dl::ConstructorRepository& repository,
                                                                        runir::kr::dl::Builder& builder,
                                                                        ygg::diagnostics::DiagnosticContext& diagnostics,
                                                                        const ModuleReferences* references)
{
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(description.cbegin(), description.cend(), diagnostic_output);
    auto scope = ygg::diagnostics::DiagnosticContext::Scope(diagnostics, error_handler);
    auto result = runir::kr::dl::grammar::ast::ConceptConstructor {};
    runir::kr::dl::grammar::parser::parse_concept_ast(description, result, error_handler);
    return parse_constructor(result, domain, ConstructorContext { repository, builder, diagnostics, references });
}

runir::kr::dl::ConstructorView<runir::kr::dl::RoleTag> parse_role(const std::string& description,
                                                                  tyr::formalism::DomainView domain,
                                                                  runir::kr::dl::ConstructorRepository& repository,
                                                                  runir::kr::dl::Builder& builder,
                                                                  ygg::diagnostics::DiagnosticContext& diagnostics,
                                                                  const ModuleReferences* references)
{
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(description.cbegin(), description.cend(), diagnostic_output);
    auto scope = ygg::diagnostics::DiagnosticContext::Scope(diagnostics, error_handler);
    auto result = runir::kr::dl::grammar::ast::RoleConstructor {};
    runir::kr::dl::grammar::parser::parse_role_ast(description, result, error_handler);
    return parse_constructor(result, domain, ConstructorContext { repository, builder, diagnostics, references });
}

runir::kr::dl::ConstructorView<runir::kr::dl::BooleanTag> parse_boolean(const std::string& description,
                                                                        tyr::formalism::DomainView domain,
                                                                        runir::kr::dl::ConstructorRepository& repository,
                                                                        runir::kr::dl::Builder& builder,
                                                                        ygg::diagnostics::DiagnosticContext& diagnostics,
                                                                        const ModuleReferences* references)
{
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(description.cbegin(), description.cend(), diagnostic_output);
    auto scope = ygg::diagnostics::DiagnosticContext::Scope(diagnostics, error_handler);
    auto result = runir::kr::dl::grammar::ast::BooleanConstructor {};
    runir::kr::dl::grammar::parser::parse_boolean_ast(description, result, error_handler);
    return parse_constructor(result, domain, ConstructorContext { repository, builder, diagnostics, references });
}

runir::kr::dl::ConstructorView<runir::kr::dl::NumericalTag> parse_numerical(const std::string& description,
                                                                            tyr::formalism::DomainView domain,
                                                                            runir::kr::dl::ConstructorRepository& repository,
                                                                            runir::kr::dl::Builder& builder,
                                                                            ygg::diagnostics::DiagnosticContext& diagnostics,
                                                                            const ModuleReferences* references)
{
    auto diagnostic_output = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(description.cbegin(), description.cend(), diagnostic_output);
    auto scope = ygg::diagnostics::DiagnosticContext::Scope(diagnostics, error_handler);
    auto result = runir::kr::dl::grammar::ast::NumericalConstructor {};
    runir::kr::dl::grammar::parser::parse_numerical_ast(description, result, error_handler);
    return parse_constructor(result, domain, ConstructorContext { repository, builder, diagnostics, references });
}

}  // namespace

runir::kr::dl::ConstructorView<runir::kr::dl::ConceptTag>
parse_concept(const std::string& description, tyr::formalism::DomainView domain, runir::kr::dl::ConstructorRepository& repository)
{
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    return parse_concept(description, domain, repository, builder, diagnostics, nullptr);
}

runir::kr::dl::ConstructorView<runir::kr::dl::RoleTag>
parse_role(const std::string& description, tyr::formalism::DomainView domain, runir::kr::dl::ConstructorRepository& repository)
{
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    return parse_role(description, domain, repository, builder, diagnostics, nullptr);
}

runir::kr::dl::ConstructorView<runir::kr::dl::BooleanTag>
parse_boolean(const std::string& description, tyr::formalism::DomainView domain, runir::kr::dl::ConstructorRepository& repository)
{
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    return parse_boolean(description, domain, repository, builder, diagnostics, nullptr);
}

runir::kr::dl::ConstructorView<runir::kr::dl::NumericalTag>
parse_numerical(const std::string& description, tyr::formalism::DomainView domain, runir::kr::dl::ConstructorRepository& repository)
{
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    return parse_numerical(description, domain, repository, builder, diagnostics, nullptr);
}

namespace
{

/// The names a module declares, so standalone expressions can refer to its registers and arguments by name.
ModuleReferences module_references(runir::kr::policy::ModuleView module)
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
parse_concept(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository)
{
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    const auto references = module_references(module);
    return parse_concept(description, domain, repository.get<runir::kr::dl::ConstructorRepository>(), builder, diagnostics, &references);
}

runir::kr::dl::ConstructorView<runir::kr::dl::RoleTag>
parse_role(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository)
{
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    const auto references = module_references(module);
    return parse_role(description, domain, repository.get<runir::kr::dl::ConstructorRepository>(), builder, diagnostics, &references);
}

runir::kr::dl::ConstructorView<runir::kr::dl::BooleanTag>
parse_boolean(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository)
{
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    const auto references = module_references(module);
    return parse_boolean(description, domain, repository.get<runir::kr::dl::ConstructorRepository>(), builder, diagnostics, &references);
}

runir::kr::dl::ConstructorView<runir::kr::dl::NumericalTag>
parse_numerical(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository)
{
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    auto builder = runir::kr::dl::Builder {};
    const auto references = module_references(module);
    return parse_numerical(description, domain, repository.get<runir::kr::dl::ConstructorRepository>(), builder, diagnostics, &references);
}

}  // namespace runir::kr::features::dl
