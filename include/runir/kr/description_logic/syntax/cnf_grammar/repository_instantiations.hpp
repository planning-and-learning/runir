// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_REPOSITORY_INSTANTIATIONS_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_REPOSITORY_INSTANTIATIONS_HPP_

// The entry points interning a builder of each of the repository's builder types goes through (yggdrasil's
// keyed_instantiations.hpp, YGG_FORMALISM_INTERNING_ENTRIES): included by the source that instantiates the repository's
// interning (src/kr/description_logic/syntax/cnf_grammar/repository.cpp), before its explicit instantiations, which define them
// (YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS). Interning a builder then calls its children's entry points, as every
// repository's does (brokkr's template rule T21).

#include "runir/kr/description_logic/syntax/cnf_grammar/repository.hpp"

#include <boost/mp11.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>

// The number of types the entry points below cover, as the macro takes it.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<runir::kr::description_logic::cnf_grammar::Builder::Types>::value == 47,
              "runir/kr/description_logic/syntax/cnf_grammar/repository_instantiations.hpp: the builder types changed: declare each one's entry point");
YGG_FORMALISM_INTERNING_ENTRIES(runir::kr::description_logic::cnf_grammar::Builder, 0, 47)

#endif
