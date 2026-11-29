// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_EQUIVALENCE_POLICY_HPP_
#define RUNIR_DATASETS_EQUIVALENCE_POLICY_HPP_

#include "runir/datasets/graph_types.hpp"

#include <concepts>
#include <tuple>
#include <tyr/planning/states/state_repository.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>

namespace runir::datasets
{

template<typename Tag>
struct EquivalencePolicy;

struct StateGraphVertexRef : urd::compared_by_identity<StateGraphVertexRef>
{
    ygg::uint_t state_graph_index = 0;
    VertexIndex state_vertex_index = 0;

    StateGraphVertexRef() = default;

    constexpr StateGraphVertexRef(ygg::uint_t state_graph_index_, VertexIndex state_vertex_index_) noexcept :
        state_graph_index(state_graph_index_),
        state_vertex_index(state_vertex_index_)
    {
    }

    static constexpr auto cista_members() noexcept
    { return urd::Members<&StateGraphVertexRef::state_graph_index, &StateGraphVertexRef::state_vertex_index> {}; }

    static constexpr auto identifying_members() noexcept
    { return urd::Members<&StateGraphVertexRef::state_graph_index, &StateGraphVertexRef::state_vertex_index> {}; }
};

template<tyr::TaskKind Kind>
struct StateGraphVertexCandidate : urd::compared_by_identity<StateGraphVertexCandidate<Kind>>
{
    ygg::uint_t state_graph_index = 0;
    /// Borrowed from the search that offers the candidate, for the call.
    tyr::planning::StateBuilderView<Kind> state;

    StateGraphVertexCandidate(ygg::uint_t state_graph_index_, tyr::planning::StateBuilderView<Kind> state_) noexcept :
        state_graph_index(state_graph_index_),
        state(std::move(state_))
    {
    }

    static constexpr auto cista_members() noexcept { return urd::Members<&StateGraphVertexCandidate::state_graph_index, &StateGraphVertexCandidate::state> {}; }

    static constexpr auto identifying_members() noexcept
    { return urd::Members<&StateGraphVertexCandidate::state_graph_index, &StateGraphVertexCandidate::state> {}; }
};

/// A policy names the representative of a state's equivalence class: get_or_create_representative(candidate, allocate)
/// returns the class's representative, calling allocate() (once) for it only where the class is new.
template<typename Policy, typename Kind>
concept IsEquivalencePolicy = tyr::TaskKind<Kind> && requires(Policy& policy, StateGraphVertexCandidate<Kind> candidate) {
    {
        policy.get_or_create_representative(candidate, [] { return StateGraphVertexRef {}; })
    } -> std::same_as<StateGraphVertexRef>;
};

}  // namespace runir::datasets

#endif
