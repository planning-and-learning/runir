// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/classifier/syntax/parser.hpp"

#include "kr/features/syntax/ast_builder.hpp"
#include "runir/kr/classifier/syntax/parser/parser.hpp"
#include <yggdrasil/diagnostics/x3.hpp>
#include "runir/kr/policy/syntax/repository.hpp"

#include <boost/spirit/home/x3/support/ast/variant.hpp>
#include <boost/variant/apply_visitor.hpp>
#include <sstream>
#include <string>
#include <type_traits>
#include <tyr/formalism/repository.hpp>
#include <unordered_map>
#include <urd/repr/maps/std_map.hpp>
#include <urd/store.hpp>
#include <utility>

namespace runir::kr::classifier
{
namespace
{

/// A builder interned through the repository, with scratch records from `builder`.
template<typename T>
auto intern(runir::kr::policy::Repository& repository, runir::kr::policy::Builder& builder, urd::builder<T, runir::kr::policy::Repository>& built)
{ return repository.insert(built, builder).first; }

/// A classifier's feature, named by its symbol; classifiers name no features, registers or arguments.
auto parse_feature(const runir::kr::classifier::ast::BooleanFeature& node,
                   tyr::formalism::DomainView domain,
                   runir::kr::features::Repository& repository,
                   const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    const auto names = runir::kr::features::Names {};
    auto builders = runir::kr::features::LanguageBuilders {};
    return runir::kr::features::named_feature(
        runir::kr::features::build_feature(node.feature, runir::kr::features::AstContext { domain, diagnostics, repository, names, builders }),
        node.symbol.text,
        repository,
        builders.features);
}

}  // namespace

ClassifierView parse_classifier(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::Repository& repository)
{
    auto builder = runir::kr::policy::Builder {};
    auto first = description.cbegin();
    const auto last = description.cend();
    auto ast = runir::kr::classifier::ast::Classifier {};
    auto errors = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(first, last, errors);
    if (!ygg::diagnostics::parse_full(first, last, parser::classifier_root(), ast, error_handler))
        throw ygg::diagnostics::DiagnosticContext::parse_error(error_handler, "Failed to parse DL classifier description.", first);
    auto diagnostics = ygg::diagnostics::DiagnosticContext {};
    const auto scope = ygg::diagnostics::DiagnosticContext::Scope(diagnostics, error_handler);

    auto data = runir::kr::policy::checkout<runir::kr::classifier::Classifier>(builder);
    data->symbol = ast.symbol.text;
    data->features.reserve(ast.features.size());
    data->clauses.reserve(ast.expression.clauses.size());
    auto symbol_to_feature =
        urd::Store<urd::map<std::string, urd::index<runir::kr::features::Feature<runir::kr::features::BooleanTag>>>, urd::stable_refs> {};
    symbol_to_feature.reserve(ast.features.size());

    for (const auto& feature : ast.features)
    {
        const auto wrapper = parse_feature(feature, domain, repository.get<runir::kr::features::Repository>(), diagnostics);
        if (!symbol_to_feature.emplace(feature.symbol.text, wrapper.index()).second)
            diagnostics.throw_at(feature.symbol, runir::kr::DuplicateDefinitionError("feature", feature.symbol.text));
        urd::append(data->features, wrapper);
    }

    const auto parse_literal = [&]<typename Literal>(const Literal& literal)
    {
        const auto it = symbol_to_feature.find(literal.symbol.text);
        if (it == symbol_to_feature.end())
            diagnostics.throw_at(literal.symbol, runir::kr::UndefinedSymbolError("feature", literal.symbol.text));

        constexpr auto polarity = std::same_as<Literal, runir::kr::classifier::ast::PositiveLiteral>;
        auto literal_data = runir::kr::policy::checkout<runir::kr::classifier::ClassifierLiteral>(builder);
        urd::assign(literal_data->feature, repository.view(it->second));
        literal_data->polarity = polarity;
        return intern(repository, builder, *literal_data);
    };

    for (const auto& ast_clause : ast.expression.clauses)
    {
        auto clause_data = runir::kr::policy::checkout<runir::kr::classifier::ClassifierClause>(builder);
        clause_data->literals.reserve(ast_clause.literals.size());
        for (const auto& ast_literal : ast_clause.literals)
            urd::append(clause_data->literals, boost::apply_visitor(parse_literal, ast_literal.get()));
        urd::append(data->clauses, intern(repository, builder, *clause_data));
    }

    return intern(repository, builder, *data);
}

}  // namespace runir::kr::classifier
