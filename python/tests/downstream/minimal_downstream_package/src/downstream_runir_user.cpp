// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include <fmt/format.h>
#include <nanobind/nanobind.h>
#include <nanobind/stl/string.h>
#include <runir/kr/classifier.hpp>
#include <runir/runir.hpp>
#include <string>
#include <tuple>
#include <urd/dot.hpp>
#include <urd/repr/graphs/csr_graph.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace nb = nanobind;

namespace
{

std::string make_graph_dot()
{
    // runir's graphs are urd graphs with their labels inside; vefr writes one as DOT.
    using Edge = std::tuple<runir::VertexIndex, runir::VertexIndex, std::string>;
    const auto edges = urd::Store<urd::sequence<Edge>> { { 0, 1, "edge" } };
    const auto names = urd::Store<urd::sequence<std::string>> { "source", "target" };
    const auto graph =
        urd::Store<urd::graph<runir::VertexIndex, std::string, std::string>, urd::frozen>(urd::graph_data<Edge, std::string> { 2, edges, {}, names });
    return urd::to_dot(graph, urd::vertex_data, urd::edge_data);
}

}  // namespace

NB_MODULE(downstream_runir_user, m) { m.def("make_graph_dot", &make_graph_dot); }
