// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_RELATIONAL_OUTPUTS_SYNTAX_AST_BUILDER_HPP_
#define RUNIR_SRC_KR_RELATIONAL_OUTPUTS_SYNTAX_AST_BUILDER_HPP_

#include "kr/features/syntax/ast_context.hpp"
#include "runir/kr/relational/expression/syntax/repository.hpp"

#include <string_view>

/// Builds queries into relational features. q_input reads an expression of any language and category as an input bound
/// to its feature.
namespace runir::kr::relational::outputs
{
using FeatureView = runir::kr::features::FeatureView<runir::kr::features::RelationTag>;

FeatureView build_feature(const expression::ast::Query& node, const runir::kr::features::AstContext& context);

/// The relational feature over a query, named `symbol` (empty: anonymous).
FeatureView intern_feature(expression::QueryView<> query,
                           std::string_view symbol,
                           runir::kr::features::Repository& repository,
                           runir::kr::features::LanguageBuilders& builders);

/// The columns of a query, by name.
using Columns = urd::Store<urd::sequence<urd::child<expression::QueryColumn, expression::Repository>>>;

Columns
build_columns(const urd::Store<urd::sequence<runir::kr::features::ast::Identifier>>& names, expression::Repository& repository, expression::Builder& builder);

/// Interns a query record of Tag and the query wrapping it.
template<typename Tag>
expression::QueryView<>
intern_query(urd::builder<expression::Query<Tag>, expression::Repository>& data, expression::Repository& repository, expression::Builder& builder)
{
    const auto record = repository.insert(data, builder).first;
    auto query = ygg::formalism::checkout<expression::Query<>>(builder);
    urd::assign(query->variant, record);
    return repository.insert(*query, builder).first;
}

}  // namespace runir::kr::relational::outputs

#endif
