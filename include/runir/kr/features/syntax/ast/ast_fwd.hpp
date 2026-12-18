// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_AST_AST_FWD_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_AST_AST_FWD_HPP_

// The Boost.MPL/Variant limits for the AST variants are set for every translation unit by the kr target's compile
// definitions, so all units agree on them regardless of include order.

#include "runir/kr/features/declarations.hpp"

#include <boost/spirit/home/x3/support/ast/position_tagged.hpp>
#include <boost/spirit/home/x3/support/ast/variant.hpp>
#include <string>
#include <utility>
#include <yggdrasil/core/config.hpp>

/// What every language's abstract syntax tree shares: names as written, and the expression of a feature category that
/// an operand from another language is (features/syntax/ast/ast.hpp defines it over the languages).
namespace runir::kr::features::ast
{
/// A name as written, with its position in the source.
struct Identifier : boost::spirit::x3::position_tagged
{
    std::string text;

    Identifier& operator=(std::string value)
    {
        text = std::move(value);
        return *this;
    }
};

struct NumericReference : boost::spirit::x3::position_tagged
{
    ygg::uint_t value {};

    NumericReference& operator=(ygg::uint_t value_)
    {
        value = value_;
        return *this;
    }
};

template<typename... Alternatives>
struct PositionedVariant : boost::spirit::x3::position_tagged, boost::spirit::x3::variant<Alternatives...>
{
    using Base = boost::spirit::x3::variant<Alternatives...>;
    using Base::Base;
    using Base::operator=;
};

/// A reference to another feature of the module by name: (:relation X), (:boolean X), (:numerical X).
struct FeatureName : boost::spirit::x3::position_tagged
{
    Identifier name;
};

/// An expression of Category in any language that produces it, or a feature name.
template<FeatureTag Category>
struct Expression;

/// An operand of Category: held by a language's constructor without naming the other languages.
template<FeatureTag Category>
using Operand = boost::spirit::x3::forward_ast<Expression<Category>>;

using RelationOperand = Operand<RelationTag>;
using BooleanOperand = Operand<runir::kr::features::BooleanTag>;
using NumericalOperand = Operand<runir::kr::features::NumericalTag>;

}  // namespace runir::kr::features::ast

#endif
