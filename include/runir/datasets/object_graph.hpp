// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_OBJECT_GRAPH_HPP_
#define RUNIR_DATASETS_OBJECT_GRAPH_HPP_

#include "runir/datasets/graph_types.hpp"
#include "runir/datasets/object_graph/repository.hpp"

#include <cstddef>
#include <memory>
#include <tuple>
#include <tyr/planning/states/state_repository.hpp>
#include <urd/repr/graphs/csr_graph.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace runir::datasets
{

/// A state's objects, each colored by the predicates it occurs in, adjacent (both ways) where they occur together in an
/// atom: a simple undirected graph, as vefr::canonical_form reads it, each object labelled by its color.
using ObjectGraph = urd::Store<urd::graph<VertexIndex, std::monostate, ColorView>, urd::frozen, urd::positional>;
// The concepts it is bound and searched by (urd/graphs.hpp): a renamed member is a compile error, not a lost feature.
static_assert(urd::incidence_graph<ObjectGraph> && urd::edge_list_graph<ObjectGraph>);

template<tyr::TaskKind Kind>
auto create_object_graph(tyr::planning::StateBuilderView<Kind> state, ColorRepository& repository) -> std::unique_ptr<ObjectGraph>;

}  // namespace runir::datasets

#endif
