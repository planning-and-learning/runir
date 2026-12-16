// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_REPOSITORY_INSTANTIATIONS_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_REPOSITORY_INSTANTIATIONS_HPP_

// The entry points interning a builder of each of the repository's builder types goes through (yggdrasil's
// keyed_instantiations.hpp, YGG_FORMALISM_INTERNING_ENTRIES): included by src/kr/features/syntax/repository.cpp, which
// defines them (brokkr's template rule T21).

#include "runir/kr/features/syntax/repository.hpp"

#include <boost/mp11.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>

// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<runir::kr::features::Builder::Types>::value == 18,
              "runir/kr/features/syntax/repository_instantiations.hpp: the builder types changed: declare each one's entry point");

YGG_FORMALISM_INTERNING_ENTRIES(runir::kr::features::Builder, 0, 18)

#endif
