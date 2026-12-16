// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_REPOSITORY_INSTANTIATIONS_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_REPOSITORY_INSTANTIATIONS_HPP_

// The entry points interning a builder of each of the repository's builder types goes through (yggdrasil's
// keyed_instantiations.hpp, YGG_FORMALISM_INTERNING_ENTRIES): included by the sources that instantiate the repository's
// interning (src/kr/description_logic/grammar/constructor_repository_{0,1}.cpp), before their explicit instantiations, each of which
// defines the entry points of its own types (YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS). A source then compiles the
// interning of its own types, and calls its children's entry points instead of compiling the interning of every type
// below its own again (brokkr's template rule T21).

#include "runir/kr/description_logic/syntax/grammar/repository.hpp"

#include <boost/mp11.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>

// The number of types the entry points below cover, as the macro takes it.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<runir::kr::description_logic::grammar::Builder::Types>::value == 45,
              "runir/kr/description_logic/syntax/grammar/repository_instantiations.hpp: the builder types changed: declare each one's entry point");

YGG_FORMALISM_INTERNING_ENTRIES(runir::kr::description_logic::grammar::Builder, 0, 45)

#endif
