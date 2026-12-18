// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_SYNTAX_AST_AST_HPP_
#define RUNIR_KR_INDEXICALS_SYNTAX_AST_AST_HPP_

#include "runir/kr/features/syntax/ast/ast_fwd.hpp"
#include "runir/kr/indexicals/declarations.hpp"

#include <boost/spirit/home/x3/support/ast/position_tagged.hpp>

/// The abstract syntax of indexicals: a module's registers ((:register r)) and call arguments ((:argument x)), each named by its position or its name.
namespace runir::kr::indexicals::ast
{
struct Reference : runir::kr::features::ast::PositionedVariant<runir::kr::features::ast::NumericReference, runir::kr::features::ast::Identifier>
{
    using Base = runir::kr::features::ast::PositionedVariant<runir::kr::features::ast::NumericReference, runir::kr::features::ast::Identifier>;
    using Base::Base;
    using Base::operator=;
};

struct Register : boost::spirit::x3::position_tagged
{
    Reference reference;
};

template<runir::kr::features::FeatureTag Category>
struct Argument : boost::spirit::x3::position_tagged
{
    Reference reference;
};

}  // namespace runir::kr::indexicals::ast

#endif
