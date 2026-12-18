// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_AST_AST_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_AST_AST_HPP_

#include "runir/kr/arithmetic/syntax/ast/ast.hpp"
#include "runir/kr/atoms/syntax/ast/ast.hpp"
#include "runir/kr/description_logic/syntax/ast/ast.hpp"
#include "runir/kr/features/syntax/ast/ast_fwd.hpp"
#include "runir/kr/indexicals/syntax/ast/ast.hpp"
#include "runir/kr/measures/syntax/ast/ast.hpp"
#include "runir/kr/propositional/syntax/ast/ast.hpp"
#include "runir/kr/relational/expression/syntax/ast/ast.hpp"

/// The expressions of each feature category: a feature name, or an expression of a language that produces the category.
/// A language's constructor holds its operands as these (Operand<Category>), so that it names no other language.
namespace runir::kr::features::ast
{
using RelationExpressionBase = PositionedVariant<FeatureName,
                                                 runir::kr::atoms::ast::Atoms,
                                                 runir::kr::description_logic::ast::ConceptConstructor,
                                                 runir::kr::description_logic::ast::RoleConstructor,
                                                 runir::kr::relational::expression::ast::Query,
                                                 runir::kr::indexicals::ast::Register,
                                                 runir::kr::indexicals::ast::Argument<RelationTag>>;

using BooleanExpressionBase = PositionedVariant<FeatureName,
                                                runir::kr::propositional::ast::Proposition,
                                                runir::kr::arithmetic::ast::Comparison,
                                                runir::kr::measures::ast::Nonempty,
                                                runir::kr::indexicals::ast::Argument<runir::kr::features::BooleanTag>>;

using NumericalExpressionBase = PositionedVariant<FeatureName,
                                                  runir::kr::arithmetic::ast::Term,
                                                  runir::kr::measures::ast::Count,
                                                  runir::kr::measures::ast::Min,
                                                  runir::kr::indexicals::ast::Argument<runir::kr::features::NumericalTag>>;

template<>
struct Expression<RelationTag> : RelationExpressionBase
{
    using Base = RelationExpressionBase;
    using Base::Base;
    using Base::operator=;
};

template<>
struct Expression<runir::kr::features::BooleanTag> : BooleanExpressionBase
{
    using Base = BooleanExpressionBase;
    using Base::Base;
    using Base::operator=;
};

template<>
struct Expression<runir::kr::features::NumericalTag> : NumericalExpressionBase
{
    using Base = NumericalExpressionBase;
    using Base::Base;
    using Base::operator=;
};

using RelationExpression = Expression<RelationTag>;
using BooleanExpression = Expression<runir::kr::features::BooleanTag>;
using NumericalExpression = Expression<runir::kr::features::NumericalTag>;

}  // namespace runir::kr::features::ast

#endif
