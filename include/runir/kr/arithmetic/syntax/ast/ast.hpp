// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_SYNTAX_AST_AST_HPP_
#define RUNIR_KR_ARITHMETIC_SYNTAX_AST_AST_HPP_

#include "runir/kr/arithmetic/declarations.hpp"
#include "runir/kr/features/syntax/ast/ast_fwd.hpp"

#include <boost/spirit/home/x3/support/ast/position_tagged.hpp>
#include <boost/spirit/home/x3/support/ast/variant.hpp>
#include <yggdrasil/core/config.hpp>

/// The abstract syntax of arithmetic: terms (constants, operations) and atoms (comparisons of terms). An operand is a
/// numerical expression of any language (features/syntax/ast/ast.hpp); the parser of a feature reads one of another
/// language, or a feature name, as an input.
namespace runir::kr::arithmetic::ast
{
using runir::kr::features::ast::PositionedVariant;
using Operand = runir::kr::features::ast::NumericalOperand;

struct Constant : boost::spirit::x3::position_tagged
{
    ygg::uint_t value = 0;
};

/// n_add .. n_max (a term) and b_eq .. b_ge (an atom).
template<typename Tag>
struct Binary : boost::spirit::x3::position_tagged
{
    Operand left_operand;
    Operand right_operand;
};

struct Term : PositionedVariant<Constant, Binary<AddTag>, Binary<SubTag>, Binary<MulTag>, Binary<DivTag>, Binary<MinTag>, Binary<MaxTag>>
{
    using Base = PositionedVariant<Constant, Binary<AddTag>, Binary<SubTag>, Binary<MulTag>, Binary<DivTag>, Binary<MinTag>, Binary<MaxTag>>;
    using Base::Base;
    using Base::operator=;
};

struct Comparison :
    PositionedVariant<Binary<NumericalEqTag>,
                      Binary<NumericalNeTag>,
                      Binary<NumericalLtTag>,
                      Binary<NumericalLeTag>,
                      Binary<NumericalGtTag>,
                      Binary<NumericalGeTag>>
{
    using Base = PositionedVariant<Binary<NumericalEqTag>,
                                   Binary<NumericalNeTag>,
                                   Binary<NumericalLtTag>,
                                   Binary<NumericalLeTag>,
                                   Binary<NumericalGtTag>,
                                   Binary<NumericalGeTag>>;
    using Base::Base;
    using Base::operator=;
};

}  // namespace runir::kr::arithmetic::ast

#endif
