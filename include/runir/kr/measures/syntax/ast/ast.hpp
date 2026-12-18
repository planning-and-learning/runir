// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_SYNTAX_AST_AST_HPP_
#define RUNIR_KR_MEASURES_SYNTAX_AST_AST_HPP_

#include "runir/kr/features/syntax/ast/ast_fwd.hpp"
#include "runir/kr/measures/declarations.hpp"

#include <boost/spirit/home/x3/support/ast/position_tagged.hpp>

/// The abstract syntax of measures: b_nonempty, n_count and n_min over a relation expression of any language.
namespace runir::kr::measures::ast
{
template<typename Tag>
struct Measure : boost::spirit::x3::position_tagged
{
    runir::kr::features::ast::RelationOperand operand;
};

/// n_min: also the column it reads, named x1 … xk.
template<>
struct Measure<MinTag> : boost::spirit::x3::position_tagged
{
    runir::kr::features::ast::Identifier column;
    runir::kr::features::ast::RelationOperand operand;
};

using Nonempty = Measure<NonemptyTag>;
using Count = Measure<CountTag>;
using Min = Measure<MinTag>;

}  // namespace runir::kr::measures::ast

#endif
