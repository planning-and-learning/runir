// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_ICP_DETAIL_PROOF_GRAPH_HPP_
#define RUNIR_KR_PS_ICP_DETAIL_PROOF_GRAPH_HPP_

#include "runir/kr/ps/icp/detail/search_node.hpp"
#include "runir/kr/ps/icp/program_executor_data.hpp"

#include <cstddef>
#include <memory>
#include <span>
#include <tuple>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>
#include <vefr/algorithms.hpp>

namespace runir::kr::ps::icp::detail
{

// The concepts it is bound and searched by (urd/graphs.hpp): a renamed member is a compile error, not a lost feature.
static_assert(urd::incidence_graph<ProgramProofGraph<IcpFamilyTag, tyr::GroundTag>> && urd::edge_list_graph<ProgramProofGraph<IcpFamilyTag, tyr::LiftedTag>>);

/// Materialize reached states and recorded transitions in discovery order, preserving parallel edges.
template<tyr::TaskKind Kind>
void build_proof_graph(ProgramProofResults<Kind>& result, const urd::Store<urd::sequence<SearchNode<Kind>>>& nodes, std::span<const Predecessor> predecessors)
{
    using VertexLabel = urd::data<ProgramProofVertexLabel<IcpFamilyTag, Kind>>;
    using Edge = std::tuple<VertexIndex, VertexIndex, urd::data<ProgramProofEdgeLabel<IcpFamilyTag>>>;

    auto vertices = urd::Store<urd::sequence<VertexLabel>> {};
    vertices.reserve(nodes.size());
    result.deadend_states.clear();
    result.open_states.clear();
    for (std::size_t i = 0; i < nodes.size(); ++i)
    {
        const auto& node = nodes[i];
        vertices.emplace_back(node.state, !node.parent, node.is_goal, !node.is_unsolvable, node.is_unsolvable);
        if (node.is_deadend)
            result.deadend_states.push_back(i);
        if (node.is_open)
            result.open_states.push_back(i);
    }
    auto edges = urd::Store<urd::sequence<Edge>> {};
    edges.reserve(predecessors.size());
    for (const auto& predecessor : predecessors)
    {
        auto label = urd::data<ProgramProofEdgeLabel<IcpFamilyTag>> {};
        if (predecessor.action)
            label.action = *predecessor.action;
        if (predecessor.rule)
            label.rule = *predecessor.rule;
        edges.emplace_back(predecessor.source, predecessor.target, std::move(label));
    }
    result.graph = std::make_shared<ProgramProofGraph<IcpFamilyTag, Kind>>(
        urd::graph_data<Edge, vertex_label_t<ProgramProofGraph<IcpFamilyTag, Kind>>> { vertices.size(), edges, {}, vertices });
    result.cycle = vefr::find_vertex_cycle(*result.graph);
}

}  // namespace runir::kr::ps::icp::detail

#endif
