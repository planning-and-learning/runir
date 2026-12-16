// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/description_logic/syntax/grammar/parser/parser_def.hpp"

namespace runir::kr::description_logic::grammar::parser
{

BOOST_SPIRIT_INSTANTIATE(description_logic_concept_root_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(description_logic_role_root_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(description_logic_boolean_root_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(description_logic_numerical_root_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(description_logic_concept_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(description_logic_role_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(description_logic_boolean_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(description_logic_numerical_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(description_logic_concept_choice_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(description_logic_role_choice_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(description_logic_boolean_choice_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(description_logic_numerical_choice_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(description_logic_query_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(description_logic_grammar_root_type, iterator_type, context_type)


#define RUNIR_DEFINE_PARSER_ACCESSORS(Dialect, Prefix)                   \
    template<>                                                           \
    concept_root_type<Dialect> const& concept_root_parser<Dialect>()     \
    { return Prefix##_concept_root; }                                    \
    template<>                                                           \
    role_root_type<Dialect> const& role_root_parser<Dialect>()           \
    { return Prefix##_role_root; }                                       \
    template<>                                                           \
    boolean_root_type<Dialect> const& boolean_root_parser<Dialect>()     \
    { return Prefix##_boolean_root; }                                    \
    template<>                                                           \
    numerical_root_type<Dialect> const& numerical_root_parser<Dialect>() \
    { return Prefix##_numerical_root; }                                  \
    template<>                                                           \
    grammar_root_type<Dialect> const& grammar_root_parser<Dialect>()     \
    { return Prefix##_grammar_root; }

RUNIR_DEFINE_PARSER_ACCESSORS(FullDialectTag, description_logic)

#undef RUNIR_DEFINE_PARSER_ACCESSORS

}  // namespace runir::kr::description_logic::grammar::parser
