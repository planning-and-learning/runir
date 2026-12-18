// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ATOMS_SYNTAX_PARSER_PARSER_HPP_
#define RUNIR_KR_ATOMS_SYNTAX_PARSER_PARSER_HPP_

#include "runir/kr/atoms/syntax/ast/ast.hpp"
#include "runir/kr/features/syntax/parser/parser.hpp"

/// The rules of atoms, defined and instantiated in src/kr/atoms/syntax/parser/parser.cpp.
namespace runir::kr::atoms::parser::rules
{
struct AtomsClass : boost::spirit::x3::annotate_on_success
{
};

using atoms_type = boost::spirit::x3::rule<AtomsClass, ast::Atoms>;

BOOST_SPIRIT_DECLARE(atoms_type)

inline constexpr atoms_type atoms = "atoms";

}  // namespace runir::kr::atoms::parser::rules

#endif
