// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_PARSER_PARSER_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_PARSER_PARSER_HPP_

#include "runir/kr/features/syntax/parser/parser.hpp"
#include "runir/kr/propositional/syntax/ast/ast.hpp"

/// The rules of propositional logic, defined and instantiated in parser_instantiations.cpp.
namespace runir::kr::propositional::parser::rules
{

struct PropositionClass : boost::spirit::x3::annotate_on_success
{
};

using proposition_type = boost::spirit::x3::rule<PropositionClass, ast::Proposition>;

BOOST_SPIRIT_DECLARE(proposition_type)

inline constexpr proposition_type proposition = "proposition";

}  // namespace runir::kr::propositional::parser::rules

#endif
