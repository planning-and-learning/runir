// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_SYNTAX_PARSER_PARSER_HPP_
#define RUNIR_KR_INDEXICALS_SYNTAX_PARSER_PARSER_HPP_

#include "runir/kr/features/syntax/parser/parser.hpp"
#include "runir/kr/indexicals/syntax/ast/ast.hpp"

/// The rules of indexicals, defined and instantiated in parser_instantiations.cpp: registers and arguments.
namespace runir::kr::indexicals::parser::rules
{

template<typename Node>
struct IndexicalClass : boost::spirit::x3::annotate_on_success
{
};

template<typename Node>
using indexical_type = boost::spirit::x3::rule<IndexicalClass<Node>, Node>;

using register_type = indexical_type<ast::Register>;

template<runir::kr::features::FeatureTag Category>
using argument_type = indexical_type<ast::Argument<Category>>;

BOOST_SPIRIT_DECLARE(register_type,
                     argument_type<runir::kr::features::RelationTag>,
                     argument_type<runir::kr::features::BooleanTag>,
                     argument_type<runir::kr::features::NumericalTag>)

inline constexpr register_type register_ = "register";

template<runir::kr::features::FeatureTag Category>
inline constexpr argument_type<Category> argument = "argument";

}  // namespace runir::kr::indexicals::parser::rules

#endif
