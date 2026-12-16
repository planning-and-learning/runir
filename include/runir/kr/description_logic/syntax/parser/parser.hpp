// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_PARSER_PARSER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_PARSER_PARSER_HPP_

#include "runir/kr/features/syntax/parser/parser.hpp"
#include "runir/kr/description_logic/syntax/ast/ast.hpp"

/// The rules of description logics, defined and instantiated in parser_instantiations.cpp: concepts and roles, whose
/// operands are relation expressions (src/kr/features/syntax/parser/parsers.hpp).
namespace runir::kr::description_logic::parser::rules
{

template<ConceptOrRoleTag Category>
struct ConstructorClass : boost::spirit::x3::annotate_on_success
{
};

template<ConceptOrRoleTag Category>
using constructor_type = boost::spirit::x3::rule<ConstructorClass<Category>, ast::Constructor<Category>>;

using concept_type = constructor_type<ConceptTag>;
using role_type = constructor_type<RoleTag>;

BOOST_SPIRIT_DECLARE(concept_type, role_type)

inline constexpr concept_type concept_ = "concept";
inline constexpr role_type role = "role";

}  // namespace runir::kr::description_logic::parser::rules

#endif
