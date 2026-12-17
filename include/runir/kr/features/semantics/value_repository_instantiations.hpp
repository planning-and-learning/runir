// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_VALUE_REPOSITORY_INSTANTIATIONS_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_VALUE_REPOSITORY_INSTANTIATIONS_HPP_

// The entry points interning a builder of each of the repository's builder types goes through (yggdrasil's
// keyed_instantiations.hpp, YGG_FORMALISM_INTERNING_ENTRIES): included by the source that instantiates the repository's
// interning (src/kr/features/semantics/value_repository.cpp), before its explicit instantiations, which define them
// (YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS). Interning a builder then calls its children's entry points, as every
// repository's does (brokkr's template rule T21).

#include "runir/kr/features/semantics/value_builder.hpp"

#include <boost/mp11.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>

// The number of types the entry points below cover, as the macro takes it.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<runir::kr::features::ValueRelationStorage::Types>::value == 4,
              "runir/kr/features/semantics/value_repository_instantiations.hpp: the builder types changed: declare each one's entry point");
YGG_FORMALISM_INTERNING_ENTRIES(runir::kr::features::ValueRelationStorage, 0, 4)

#endif
