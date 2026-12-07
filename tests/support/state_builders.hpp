// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_TESTS_SUPPORT_STATE_BUILDERS_HPP_
#define RUNIR_TESTS_SUPPORT_STATE_BUILDERS_HPP_

#include <tyr/planning/states/state_builder.hpp>
#include <urd/elements/child.hpp>
#include <urd/elements/handle.hpp>

namespace runir::tests
{

/// A part of a state builder built on the heap (urd::make_owned), not checked out of a repository's pools.
template<typename T, typename C, typename K>
void build_on_heap(urd::basic_child<T, C, K>& part)
{
    urd::builder_of(part, [] { return urd::make_owned<urd::builder<T, C>>(); });
}

/// A state builder outside any repository: each of its parts built on the heap.
template<tyr::TaskKind Kind>
tyr::planning::StateBuilder<Kind> heap_state_builder()
{
    auto state = tyr::planning::StateBuilder<Kind> {};
    build_on_heap(state.fact_storage);
    build_on_heap(state.atom_storage);
    build_on_heap(state.numeric_storage);
    build_on_heap(state.timeline);
    return state;
}

}

#endif
