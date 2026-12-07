// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_EXECUTION_REPOSITORY_INSTANTIATIONS_HPP_
#define RUNIR_KR_PS_EXECUTION_REPOSITORY_INSTANTIATIONS_HPP_

// The entry points interning a builder of each of the repository's builder types goes through (yggdrasil's
// keyed_instantiations.hpp, YGG_FORMALISM_INTERNING_ENTRIES): included by the source that instantiates the repository's
// interning (src/kr/task_context.cpp), before its explicit instantiations, which define them
// (YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS). Interning a builder then calls its children's entry points, as every
// repository's does (brokkr's template rule T21).

#include "runir/kr/ps/execution_repository.hpp"
#include "runir/kr/ps/ext/execution_repository_types.hpp"
#include "runir/kr/ps/icp/execution_repository_types.hpp"

#include <boost/mp11.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>

// The number of types the entry points below cover, as the macro takes it.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<runir::kr::ps::ext::ControlBuilder::Types>::value == 8,
              "runir/kr/ps/execution_repository_instantiations.hpp: the builder types changed: declare each one's entry point");
YGG_FORMALISM_INTERNING_ENTRIES(runir::kr::ps::ext::ControlBuilder, 0, 8)

// The number of types the entry points below cover, as the macro takes it.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<runir::kr::ps::icp::ControlBuilder::Types>::value == 7,
              "runir/kr/ps/execution_repository_instantiations.hpp: the builder types changed: declare each one's entry point");
YGG_FORMALISM_INTERNING_ENTRIES(runir::kr::ps::icp::ControlBuilder, 0, 7)

// The number of types the entry points below cover, as the macro takes it.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<runir::kr::ps::ext::GroundExecutionBuilder::Types>::value == 14,
              "runir/kr/ps/execution_repository_instantiations.hpp: the builder types changed: declare each one's entry point");
YGG_FORMALISM_INTERNING_ENTRIES(runir::kr::ps::ext::GroundExecutionBuilder, 0, 14)

// The number of types the entry points below cover, as the macro takes it.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<runir::kr::ps::ext::LiftedExecutionBuilder::Types>::value == 14,
              "runir/kr/ps/execution_repository_instantiations.hpp: the builder types changed: declare each one's entry point");
YGG_FORMALISM_INTERNING_ENTRIES(runir::kr::ps::ext::LiftedExecutionBuilder, 0, 14)

// The number of types the entry points below cover, as the macro takes it.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<runir::kr::ps::icp::GroundExecutionBuilder::Types>::value == 13,
              "runir/kr/ps/execution_repository_instantiations.hpp: the builder types changed: declare each one's entry point");
YGG_FORMALISM_INTERNING_ENTRIES(runir::kr::ps::icp::GroundExecutionBuilder, 0, 13)

// The number of types the entry points below cover, as the macro takes it.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<runir::kr::ps::icp::LiftedExecutionBuilder::Types>::value == 13,
              "runir/kr/ps/execution_repository_instantiations.hpp: the builder types changed: declare each one's entry point");
YGG_FORMALISM_INTERNING_ENTRIES(runir::kr::ps::icp::LiftedExecutionBuilder, 0, 13)

#endif
