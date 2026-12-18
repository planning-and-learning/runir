// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_EXECUTION_REPOSITORY_INSTANTIATIONS_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_EXECUTION_REPOSITORY_INSTANTIATIONS_HPP_

// The entry points interning a builder of each of the repository's builder types goes through (yggdrasil's
// keyed_instantiations.hpp, YGG_FORMALISM_INTERNING_ENTRIES): included by the source that instantiates the repository's
// interning (src/kr/task_context.cpp), before its explicit instantiations, which define them
// (YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS). Interning a builder then calls its children's entry points, as every
// repository's does (brokkr's template rule T21).

#include "runir/kr/policy/semantics/execution_repository_types.hpp"

#include <boost/mp11.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>

// The number of types the entry points below cover, as the macro takes it.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<runir::kr::policy::ControlBuilder::Types>::value == 4,
              "runir/kr/policy/semantics/execution_repository_instantiations.hpp: the builder types changed: declare each one's entry point");
YGG_FORMALISM_INTERNING_ENTRIES(runir::kr::policy::ControlBuilder, 0, 4)

// The number of types the entry points below cover, as the macro takes it.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<runir::kr::policy::GroundExecutionBuilder::Types>::value == 10,
              "runir/kr/policy/semantics/execution_repository_instantiations.hpp: the builder types changed: declare each one's entry point");
YGG_FORMALISM_INTERNING_ENTRIES(runir::kr::policy::GroundExecutionBuilder, 0, 10)

// The number of types the entry points below cover, as the macro takes it.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<runir::kr::policy::LiftedExecutionBuilder::Types>::value == 10,
              "runir/kr/policy/semantics/execution_repository_instantiations.hpp: the builder types changed: declare each one's entry point");
YGG_FORMALISM_INTERNING_ENTRIES(runir::kr::policy::LiftedExecutionBuilder, 0, 10)

#endif
