// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_REPOSITORY_INSTANTIATIONS_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_REPOSITORY_INSTANTIATIONS_HPP_

// The entry points interning a builder of each of the repository's builder types goes through (yggdrasil's
// keyed_instantiations.hpp, YGG_FORMALISM_INTERNING_ENTRIES): included by the source that instantiates the repository's
// interning (src/kr/relational/expression/syntax/repository.cpp), before its explicit instantiations (brokkr's template
// rule T21).

#include "runir/kr/relational/expression/syntax/repository.hpp"

#include <boost/mp11.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>

// The number of types the entry points below cover, as the macro takes it.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<runir::kr::relational::expression::Builder::Types>::value == 23,
              "runir/kr/relational/expression/syntax/repository_instantiations.hpp: the builder types changed: declare each one's entry point");
YGG_FORMALISM_INTERNING_ENTRIES(runir::kr::relational::expression::Builder, 0, 23)

#endif
