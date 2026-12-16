// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_SYNTAX_AST_AST_HPP_
#define RUNIR_KR_CLASSIFIER_SYNTAX_AST_AST_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/description_logic/syntax/grammar/ast/ast.hpp"

#include <boost/spirit/home/x3/support/ast/position_tagged.hpp>
#include <boost/spirit/home/x3/support/ast/variant.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::classifier::ast
{

template<typename... Alternatives>
struct PositionedVariant : boost::spirit::x3::position_tagged, boost::spirit::x3::variant<Alternatives...>
{
    using Base = boost::spirit::x3::variant<Alternatives...>;
    using Base::Base;
    using Base::operator=;
};

struct BooleanFeature : boost::spirit::x3::position_tagged
{
    runir::kr::description_logic::grammar::ast::Identifier symbol;
    runir::kr::description_logic::grammar::ast::Constructor<runir::kr::description_logic::BooleanTag> feature;
};

struct PositiveLiteral : boost::spirit::x3::position_tagged
{
    runir::kr::description_logic::grammar::ast::Identifier symbol;
};

struct NegativeLiteral : boost::spirit::x3::position_tagged
{
    runir::kr::description_logic::grammar::ast::Identifier symbol;
};

using Literal = PositionedVariant<PositiveLiteral, NegativeLiteral>;

struct Conjunction : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Literal>> literals;
};

struct Disjunction : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Conjunction>> clauses;
};

struct Classifier : boost::spirit::x3::position_tagged
{
    using storage = urd::interned;
    runir::kr::description_logic::grammar::ast::Identifier symbol;
    urd::Store<urd::sequence<BooleanFeature>> features;
    Disjunction expression;
};

}  // namespace runir::kr::classifier::ast

#endif
