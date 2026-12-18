// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_EQUIVALENCE_GRAPH_HPP_
#define RUNIR_DATASETS_EQUIVALENCE_GRAPH_HPP_

#include "runir/datasets/config.hpp"
#include "runir/datasets/declarations.hpp"
#include "runir/datasets/equivalence_policy.hpp"
#include "runir/datasets/graph_types.hpp"
#include "runir/datasets/object_graph.hpp"
#include "runir/datasets/state_graph.hpp"
#include "runir/datasets/task_class.hpp"

#include <fmt/base.h>
#include <limits>
#include <memory>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <urd/elements/concepts.hpp>
#include <urd/repr/graphs/csr_graph.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>
#include <yggdrasil/core/config.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{
template<>
struct data<runir::datasets::EquivalenceVertexLabel>
{
    ygg::uint_t state_graph_index {};
    runir::VertexIndex state_vertex_index {};

    data() = default;

    data(ygg::uint_t state_graph_index_, runir::VertexIndex state_vertex_index_) noexcept :
        state_graph_index(state_graph_index_),
        state_vertex_index(state_vertex_index_)
    {
    }

    static constexpr bool copyable() noexcept
    {
        static_assert(std::is_trivially_copyable_v<data>, "a copyable record is trivially copyable");
        return true;
    }

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"state_graph_index", &data::state_graph_index>, urd::field<"state_vertex_index", &data::state_vertex_index>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }
};

template<>
struct data<runir::datasets::AnnotatedEquivalenceVertexLabel>
{
    ygg::uint_t state_graph_index {};
    runir::VertexIndex state_vertex_index {};
    ygg::float_t goal_distance {};
    bool is_initial {};
    bool is_goal {};
    bool is_alive {};
    bool is_unsolvable {};

    data() = default;

    data(ygg::uint_t state_graph_index_,
         runir::VertexIndex state_vertex_index_,
         ygg::float_t goal_distance_,
         bool is_initial_,
         bool is_goal_,
         bool is_alive_,
         bool is_unsolvable_) noexcept :
        state_graph_index(state_graph_index_),
        state_vertex_index(state_vertex_index_),
        goal_distance(goal_distance_),
        is_initial(is_initial_),
        is_goal(is_goal_),
        is_alive(is_alive_),
        is_unsolvable(is_unsolvable_)
    {
    }

    static constexpr bool copyable() noexcept
    {
        static_assert(std::is_trivially_copyable_v<data>, "a copyable record is trivially copyable");
        return true;
    }

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"state_graph_index", &data::state_graph_index>,
                           urd::field<"state_vertex_index", &data::state_vertex_index>,
                           urd::field<"goal_distance", &data::goal_distance>,
                           urd::field<"is_initial", &data::is_initial>,
                           urd::field<"is_goal", &data::is_goal>,
                           urd::field<"is_alive", &data::is_alive>,
                           urd::field<"is_unsolvable", &data::is_unsolvable>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }
};

template<>
struct data<runir::datasets::EquivalenceEdgeLabel>
{
    ygg::uint_t state_graph_index {};
    runir::EdgeIndex state_edge_index {};

    data() = default;

    data(ygg::uint_t state_graph_index_, runir::EdgeIndex state_edge_index_) noexcept :
        state_graph_index(state_graph_index_),
        state_edge_index(state_edge_index_)
    {
    }

    static constexpr bool copyable() noexcept
    {
        static_assert(std::is_trivially_copyable_v<data>, "a copyable record is trivially copyable");
        return true;
    }

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"state_graph_index", &data::state_graph_index>, urd::field<"state_edge_index", &data::state_edge_index>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }
};
}  // namespace urd

namespace runir::datasets
{

/// The classes of states the equivalence policy finds across tasks, each represented by a state of a state graph, and an
/// edge between two classes where a transition leads from a state of one to a state of the other (labelled by the first
/// such transition, by its number in its state graph): a frozen graph that keeps its in-edges.
using EquivalenceGraph =
    urd::Store<urd::graph<VertexIndex, urd::data<EquivalenceEdgeLabel>, urd::data<EquivalenceVertexLabel>>, urd::frozen, urd::bidirectional>;

/// An equivalence graph whose classes know their goal distance and whether they are initial, goal, alive or unsolvable.
using AnnotatedEquivalenceGraph =
    urd::Store<urd::graph<VertexIndex, urd::data<EquivalenceEdgeLabel>, urd::data<AnnotatedEquivalenceVertexLabel>>, urd::frozen, urd::bidirectional>;
// The concepts it is bound and searched by (urd/graphs.hpp): a renamed member is a compile error, not a lost feature.
static_assert(urd::bidirectional_graph<EquivalenceGraph> && urd::edge_list_graph<EquivalenceGraph>);
static_assert(urd::bidirectional_graph<AnnotatedEquivalenceGraph> && urd::edge_list_graph<AnnotatedEquivalenceGraph>);

template<tyr::TaskKind Kind>
struct EquivalenceGraphConstructionResult
{
    urd::Store<urd::sequence<StateGraphGenerationResult<Kind>>> state_graph_results;
    std::unique_ptr<EquivalenceGraph> graph;
};

struct EquivalenceGraphGenerationOptions
{
    StateGraphGenerationOptions state_graph_options;
    EquivalencePolicyMode policy_mode = EquivalencePolicyMode::IDENTITY;
};

template<tyr::TaskKind Kind, IsEquivalencePolicy<Kind> Policy>
auto generate_equivalence_graph(TaskSearchContextList<Kind>& contexts,
                                Policy& policy,
                                const StateGraphGenerationOptions& state_graph_options = StateGraphGenerationOptions())
    -> EquivalenceGraphConstructionResult<Kind>;

template<tyr::TaskKind Kind>
auto generate_equivalence_graph(TaskSearchContextList<Kind>& contexts, const EquivalenceGraphGenerationOptions& options, ColorRepository& color_repository)
    -> EquivalenceGraphConstructionResult<Kind>;

}  // namespace runir::datasets

// Defined in src/datasets/formatter.cpp.

/// An equivalence graph, as DOT (urd::to_dot): each vertex and edge labelled by its label.
template<>
struct fmt::formatter<runir::datasets::EquivalenceGraph> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::datasets::EquivalenceGraph& value, fmt::format_context& context) const;
};

/// An equivalence graph's vertex: state_graph and state_vertex, one per line.
template<>
struct fmt::formatter<urd::data<runir::datasets::EquivalenceVertexLabel>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::data<runir::datasets::EquivalenceVertexLabel>& value, fmt::format_context& context) const;
};

/// An annotated equivalence graph's vertex: state_graph, state_vertex, goal_distance, initial, goal, alive and unsolvable, one per line.
template<>
struct fmt::formatter<urd::data<runir::datasets::AnnotatedEquivalenceVertexLabel>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::data<runir::datasets::AnnotatedEquivalenceVertexLabel>& value, fmt::format_context& context) const;
};

/// An equivalence graph's edge: state_graph and state_edge, one per line.
template<>
struct fmt::formatter<urd::data<runir::datasets::EquivalenceEdgeLabel>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::data<runir::datasets::EquivalenceEdgeLabel>& value, fmt::format_context& context) const;
};

#endif
