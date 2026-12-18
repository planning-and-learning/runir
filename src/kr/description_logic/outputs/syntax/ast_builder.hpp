// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_DESCRIPTION_LOGIC_OUTPUTS_SYNTAX_AST_BUILDER_HPP_
#define RUNIR_SRC_KR_DESCRIPTION_LOGIC_OUTPUTS_SYNTAX_AST_BUILDER_HPP_

#include "kr/features/syntax/ast_context.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"

#include <string_view>

/// Builds concepts and roles into DL records. An operand that is not a DL expression of its category (a feature name,
/// an expression of another language) is an input bound to its feature, of the arity of the operand.
namespace runir::kr::description_logic::outputs
{
ConstructorView<ConceptTag> build_constructor(const ast::ConceptConstructor& node, const runir::kr::features::AstContext& context);
ConstructorView<RoleTag> build_constructor(const ast::RoleConstructor& node, const runir::kr::features::AstContext& context);

/// A relation expression as a constructor of Category: a DL expression of Category as it is, any other relation of the
/// arity of Category an input bound to its feature.
template<ConceptOrRoleTag Category>
ConstructorView<Category> build_expression(const runir::kr::features::ast::RelationExpression& node, const runir::kr::features::AstContext& context);

/// The feature over a DL constructor, named `symbol` (empty: anonymous): where the constructor is only an input, the
/// feature it is bound to.
template<ConceptOrRoleTag Category>
runir::kr::features::FeatureView<runir::kr::features::RelationTag> intern_feature(ConstructorView<Category> constructor,
                                                                                  std::string_view symbol,
                                                                                  runir::kr::features::Repository& repository,
                                                                                  runir::kr::features::LanguageBuilders& builders);

}  // namespace runir::kr::description_logic::outputs

#endif
