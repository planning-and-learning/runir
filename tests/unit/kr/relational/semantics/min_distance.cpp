// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/semantics/min_distance.hpp"

#include "kr/relational/query_helpers.hpp"
#include "runir/kr/relational/semantics/query_evaluation.hpp"
#include "runir/kr/relational/semantics/relation_view.hpp"

#include <array>
#include <cstddef>
#include <cstring>
#include <gtest/gtest.h>
#include <map>
#include <random>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/values/dense_set.hpp>
#include <urd/store.hpp>

namespace
{
using Column = urd::index<ygg::Column>;
using runir::tests::borrow;
using runir::tests::Relation;
using runir::tests::scratch;
using runir::tests::values_of;
using ygg::uint_t;

using namespace runir::tests::distances;

/// Runs `steps` states; each mutates the inputs and maybe the sources and targets, then compares guided distances
/// (blind and with a consistent heuristic) against runir::kr::relational::min_distance over the fully evaluated edges.
/// `maximal` are inputs whose edges include those of every state.
template<typename Mutate>
void check_sequence(runir::kr::relational::QueryView<> edges,
                    const urd::Store<urd::sequence<Relation>>& maximal,
                    urd::Store<urd::sequence<Relation>>& inputs,
                    const urd::Store<urd::set<size_t>, urd::dense>& static_slots,
                    Relation& sources,
                    Relation& targets,
                    size_t steps,
                    Mutate mutate)
{
    const auto k = sources.columns().size();
    const auto plan = runir::kr::relational::make_distance_plan(sources.columns(), columns_of(edges), targets.columns(), Column(99));
    auto blind = runir::kr::relational::MinDistance(scratch(), edges, plan, static_slots);
    auto guided = runir::kr::relational::MinDistance<HalfDistance>(scratch(), edges, plan, static_slots);
    auto evaluator = runir::kr::relational::QueryEvaluator(scratch(), runir::kr::relational::compile_plan({ edges }));
    evaluator.evaluate(borrow_all(maximal));
    auto supergraph = Relation(evaluator.result().columns());
    for (size_t i = 0; i < evaluator.result().rows().size(); ++i)
        supergraph.insert(values_of(evaluator.result().row(i)));
    auto heuristic = HalfDistance {};
    heuristic.columns = sources.columns();
    auto workspace = runir::kr::relational::DistanceWorkspace(plan);
    auto result = Relation(plan.output_columns);
    auto checked = static_cast<size_t>(0);
    for (size_t step = 0; step < steps; ++step)
    {
        mutate(step);
        const auto views = borrow_all(inputs);
        evaluator.evaluate(views);
        const auto materialized = evaluator.result();
        auto edge_relation = Relation(materialized.columns());
        for (size_t i = 0; i < materialized.rows().size(); ++i)
            edge_relation.insert(values_of(materialized.row(i)));
        const auto expected = runir::kr::relational::min_distance(borrow(sources), borrow(edge_relation), borrow(targets), plan, result, workspace);
        const auto input = [&](size_t slot) { return views[slot]; };
        heuristic.distances = distances_to(borrow(supergraph), borrow(targets), k);
        ASSERT_EQ(blind.min_distance(input, borrow(sources), borrow(targets)), expected) << "step " << step;
        ASSERT_EQ(guided.min_distance(input, borrow(sources), borrow(targets), heuristic), expected) << "step " << step;
        checked += expected != std::numeric_limits<ygg::uint_t>::max();
    }
    EXPECT_GT(checked, steps / 8);
    EXPECT_GT(guided.statistics().tree_hits, 0);
    EXPECT_GT(guided.statistics().backward_vertices, 0);
}

const Column x(0), y(1), a(10), b(11), a2(12), b2(13);

class RelationalMinDistance : public testing::TestWithParam<unsigned>
{
};

TEST_P(RelationalMinDistance, SingleColumnEdgesUnderChanges)
{
    auto repository = runir::tests::qb::repository();
    const auto edges = runir::tests::qb::input(repository, 0, { x, y });
    auto inputs = urd::Store<urd::sequence<Relation>>();
    inputs.emplace_back(runir::tests::ops::cols({ x, y }));
    auto sources = Relation(runir::tests::ops::cols({ x }));
    auto targets = Relation(runir::tests::ops::cols({ y }));
    auto random = std::mt19937(GetParam());
    const auto vertex = [&] { return static_cast<ygg::uint_t>(random() % 12); };
    auto maximal = urd::Store<urd::sequence<Relation>>();
    maximal.emplace_back(runir::tests::ops::cols({ x, y }));
    for (ygg::uint_t v = 0; v < 12; ++v)
        for (ygg::uint_t w = 0; w < 12; ++w)
            maximal[0].insert(std::array { ygg::encode_value(v), ygg::encode_value(w) });
    check_sequence(edges,
                   maximal,
                   inputs,
                   {},
                   sources,
                   targets,
                   300,
                   [&](size_t step)
                   {
                       if (step % 25 == 0)
                       {
                           targets.clear();
                           for (int i = 0; i < 2; ++i)
                               targets.insert(std::array { ygg::encode_value(vertex()) });
                       }
                       sources.clear();
                       sources.insert(std::array { ygg::encode_value(vertex()) });
                       if (step % 7 == 0)
                           sources.insert(std::array { ygg::encode_value(vertex()) });
                       for (int i = 0; i < 3; ++i)
                       {
                           const auto edge = std::array { ygg::encode_value(vertex()), ygg::encode_value(vertex()) };
                           if (inputs[0].contains(edge))
                               inputs[0].erase(edge);
                           else
                               inputs[0].insert(edge);
                       }
                   });
}

TEST_P(RelationalMinDistance, PairEdgesWithJoinsUnionsSelectionsAndDifferences)
{
    auto repository = runir::tests::qb::repository();
    namespace qb = runir::tests::qb;
    // Slots: 0 moves (x, y), 1 free cells (x), 2 blocked pairs (x, y), 3 static steps (x, y), 4 static identity (x, y).
    const auto moves = qb::input(repository, 0, { x, y });
    const auto free = qb::input(repository, 1, { x });
    const auto blocked = qb::input(repository, 2, { x, y });
    const auto steps = qb::input(repository, 3, { x, y });
    const auto identity = qb::input(repository, 4, { x, y });
    const auto first = qb::project(repository,
                                   qb::join(repository,
                                            qb::join(repository, qb::rename(repository, moves, { a, a2 }), qb::rename(repository, free, { a2 })),
                                            qb::rename(repository, identity, { b, b2 })),
                                   { a, b, a2, b2 });
    const auto variable_order = std::array { a, b, a2, b2 };
    const auto inputs_of_second = std::array { qb::rename(repository, steps, { b, b2 }), qb::rename(repository, identity, { a, a2 }) };
    const auto second =
        qb::project(repository,
                    qb::generic_join(repository, std::span<const runir::kr::relational::QueryView<>>(inputs_of_second), std::span<const Column>(variable_order)),
                    { a, b, a2, b2 });
    const auto teleport = qb::project(repository,
                                      qb::join(repository,
                                               qb::select_value(repository, qb::rename(repository, moves, { a, a2 }), a, static_cast<ygg::uint_t>(0)),
                                               qb::rename(repository, identity, { b, b2 })),
                                      { a, b, a2, b2 });
    const auto all = qb::union_(repository, qb::union_(repository, first, second), teleport);
    // Safe-range negation: no edge may enter a blocked pair, nor end on equal coordinates.
    const auto diagonal = qb::select_equal(repository, all, a2, b2);
    const auto edges = qb::difference(repository, qb::antijoin(repository, all, qb::rename(repository, blocked, { a2, b2 })), diagonal);

    auto inputs = urd::Store<urd::sequence<Relation>>();
    for (const auto& columns : urd::Store<urd::sequence<urd::Store<urd::sequence<Column>>>> { { x, y }, { x }, { x, y }, { x, y }, { x, y } })
        inputs.emplace_back(runir::tests::qb::columns_of(std::span<const Column>(columns)));
    constexpr ygg::uint_t n = 6;
    for (ygg::uint_t v = 0; v < n; ++v)
    {
        inputs[1].insert(std::array { ygg::encode_value(v) });
        for (ygg::uint_t w = 0; w < n; w += 2)
            inputs[0].insert(std::array { ygg::encode_value(v), ygg::encode_value(((v + w + 1) % n)) });
        inputs[4].insert(std::array { ygg::encode_value(v), ygg::encode_value(v) });
        inputs[3].insert(std::array { ygg::encode_value(v), ygg::encode_value(((v + 1) % n)) });
    }
    auto sources = Relation(runir::tests::ops::cols({ a, b }));
    auto targets = Relation(runir::tests::ops::cols({ a2, b2 }));
    auto random = std::mt19937(GetParam());
    const auto value = [&] { return static_cast<ygg::uint_t>(random() % n); };
    const auto toggle = [](Relation& relation, auto row)
    {
        if (!relation.erase(row))
            relation.insert(row);
    };
    auto maximal = urd::Store<urd::sequence<Relation>>();
    for (const auto& input : inputs)
        maximal.emplace_back(input.columns());
    for (ygg::uint_t v = 0; v < n; ++v)
    {
        maximal[1].insert(std::array { ygg::encode_value(v) });
        for (ygg::uint_t w = 0; w < n; ++w)
            maximal[0].insert(std::array { ygg::encode_value(v), ygg::encode_value(w) });
        maximal[3].insert(std::array { ygg::encode_value(v), ygg::encode_value(((v + 1) % n)) });
        maximal[4].insert(std::array { ygg::encode_value(v), ygg::encode_value(v) });
    }
    check_sequence(edges,
                   maximal,
                   inputs,
                   { 3, 4 },
                   sources,
                   targets,
                   300,
                   [&](size_t step)
                   {
                       if (step % 30 == 0)
                       {
                           targets.clear();
                           targets.insert(std::array { ygg::encode_value(value()), ygg::encode_value(value()) });
                           targets.insert(std::array { ygg::encode_value(value()), ygg::encode_value(value()) });
                       }
                       sources.clear();
                       sources.insert(std::array { ygg::encode_value(value()), ygg::encode_value(value()) });
                       toggle(inputs[0], std::array { ygg::encode_value(value()), ygg::encode_value(value()) });
                       toggle(inputs[1], std::array { ygg::encode_value(value()) });
                       if (step % 3 == 0)
                           toggle(inputs[2], std::array { ygg::encode_value(value()), ygg::encode_value(value()) });
                   });
}

TEST_P(RelationalMinDistance, RelationEdgesUnderChanges)
{
    constexpr ygg::uint_t n = 12;
    auto edges = Relation(runir::tests::ops::cols({ x, y }));
    auto sources = Relation(runir::tests::ops::cols({ x }));
    auto targets = Relation(runir::tests::ops::cols({ y }));
    const auto plan = runir::kr::relational::make_distance_plan(sources.columns(), edges.columns(), targets.columns(), Column(99));
    auto blind = runir::kr::relational::MinDistance(scratch(), plan);
    auto guided = runir::kr::relational::MinDistance<HalfDistance>(scratch(), plan);
    auto complete = Relation(runir::tests::ops::cols({ x, y }));
    for (ygg::uint_t v = 0; v < n; ++v)
        for (ygg::uint_t w = 0; w < n; ++w)
            complete.insert(std::array { ygg::encode_value(v), ygg::encode_value(w) });
    auto heuristic = HalfDistance {};
    heuristic.columns = sources.columns();
    auto workspace = runir::kr::relational::DistanceWorkspace(plan);
    auto result = Relation(plan.output_columns);
    auto random = std::mt19937(GetParam());
    const auto vertex = [&] { return static_cast<ygg::uint_t>(random() % n); };
    for (size_t step = 0; step < 300; ++step)
    {
        if (step % 25 == 0)
        {
            targets.clear();
            targets.insert(std::array { ygg::encode_value(vertex()) });
            targets.insert(std::array { ygg::encode_value(vertex()) });
            heuristic.distances = distances_to(borrow(complete), borrow(targets), 1);
        }
        sources.clear();
        sources.insert(std::array { ygg::encode_value(vertex()) });
        const auto changed = step % 3 == 0;
        if (changed)
            for (int i = 0; i < 3; ++i)
            {
                const auto edge = std::array { ygg::encode_value(vertex()), ygg::encode_value(vertex()) };
                if (edges.contains(edge))
                    edges.erase(edge);
                else
                    edges.insert(edge);
            }
        const auto expected = runir::kr::relational::min_distance(borrow(sources), borrow(edges), borrow(targets), plan, result, workspace);
        const auto edge_view = borrow(edges);
        const auto edge_input = [&](size_t) -> const auto& { return edge_view; };
        ASSERT_EQ(blind.min_distance(edge_input, borrow(sources), borrow(targets)), expected) << "step " << step;
        ASSERT_EQ(guided.min_distance(edge_input, borrow(sources), borrow(targets), heuristic), expected) << "step " << step;
    }
    EXPECT_GT(guided.statistics().tree_hits, 0);
}

/// Vertices are uint_t values; edges are adjacency lists.
struct ListGraph
{
    using Bytes = std::array<ygg::Value, 1>;

    urd::Store<urd::sequence<urd::Store<urd::sequence<ygg::uint_t>>>> out;
    urd::Store<urd::sequence<urd::Store<urd::sequence<ygg::uint_t>>>> in;

    static ygg::uint_t id(std::span<const ygg::Value> vertex) { return ygg::decode_value<ygg::uint_t>(vertex[0]); }

    static Bytes bytes(ygg::uint_t value) { return Bytes { ygg::encode_value(value) }; }

    template<typename OnVertex>
    static void each(const urd::Store<urd::sequence<ygg::uint_t>>& vertices, const OnVertex& on_vertex)
    {
        for (const auto w : vertices)
            if (const auto encoded = bytes(w); !on_vertex(std::span<const ygg::Value>(encoded)))
                return;
    }

    template<typename OnVertex>
    void successors(std::span<const ygg::Value> vertex, const OnVertex& on_vertex)
    { each(out[id(vertex)], on_vertex); }

    template<typename OnVertex>
    void predecessors(std::span<const ygg::Value> vertex, const OnVertex& on_vertex)
    { each(in[id(vertex)], on_vertex); }

    bool edge_exists(std::span<const ygg::Value> from, std::span<const ygg::Value> to)
    { return std::ranges::find(out[id(from)], id(to)) != out[id(from)].end(); }
};

struct ListVertices
{
    urd::Store<urd::sequence<ListGraph::Bytes>> stored_rows;

    [[nodiscard]] const urd::Store<urd::sequence<ListGraph::Bytes>>& rows() const noexcept { return stored_rows; }

    [[nodiscard]] std::span<const ygg::Value> row(size_t i) const { return stored_rows[i]; }
};

/// AStar::path() visits a shortest path from a source to a target, whether the search ends at a target or on a stored
/// chain of the backward frontier.
TEST_P(RelationalMinDistance, AStarPathIsAShortestPath)
{
    auto rng = std::mt19937(GetParam());
    const auto n = static_cast<ygg::uint_t>(40);
    auto paths = static_cast<size_t>(0);
    auto chains = static_cast<size_t>(0);  // Paths that end on a stored chain.
    auto heuristic = runir::kr::relational::BlindDistanceHeuristic {};
    auto tree = runir::kr::relational::SearchTree {};
    auto backward = runir::kr::relational::BackwardFrontier {};
    auto storage = runir::kr::relational::AStarStorage {};
    for (size_t trial = 0; trial < 50; ++trial)
    {
        auto graph = ListGraph { urd::Store<urd::sequence<urd::Store<urd::sequence<ygg::uint_t>>>>(n),
                                 urd::Store<urd::sequence<urd::Store<urd::sequence<ygg::uint_t>>>>(n) };
        for (size_t e = 0; e < 70; ++e)
        {
            const auto u = static_cast<ygg::uint_t>(rng() % n);
            const auto v = static_cast<ygg::uint_t>(rng() % n);
            if (u != v && std::ranges::find(graph.out[u], v) == graph.out[u].end())
            {
                graph.out[u].push_back(v);
                graph.in[v].push_back(u);
            }
        }
        auto sources = ListVertices {};
        auto targets = runir::kr::relational::VertexSet();
        tree.clear();
        auto ids = urd::Store<urd::sequence<runir::kr::relational::VertexSet::handle_type>>();
        for (size_t i = 0; i < 2; ++i)
        {
            sources.stored_rows.push_back(ListGraph::bytes(static_cast<ygg::uint_t>(rng() % n)));
            const auto target = ListGraph::bytes(static_cast<ygg::uint_t>(rng() % n));
            if (targets.insert(std::span<const ygg::Value>(target)).second)
                ids.push_back(tree.ensure(target, heuristic));
        }
        backward.start(tree, ids);
        auto search = runir::kr::relational::AStar<ListGraph, runir::kr::relational::BlindDistanceHeuristic>(graph, tree, backward, heuristic, targets, storage, 0);
        const auto distance = search.run(sources);
        if (distance == std::numeric_limits<ygg::uint_t>::max())
            continue;
        auto path = urd::Store<urd::sequence<ygg::uint_t>>();
        search.path([&](std::span<const ygg::Value> vertex) { path.push_back(ListGraph::id(vertex)); });
        // Visited: where the search ended back to its source (the only source on the path, as sources have g = 0),
        // then the stored chain from where it ended to a target.
        const auto is_source = [&](ygg::uint_t v) { return std::ranges::any_of(sources.rows(), [&](const auto& row) { return ListGraph::id(row) == v; }); };
        const auto edge = [&](ygg::uint_t u, ygg::uint_t v) { return graph.edge_exists(ListGraph::bytes(u), ListGraph::bytes(v)); };
        const auto source = static_cast<size_t>(std::ranges::find_if(path, is_source) - path.begin());
        ASSERT_LT(source, path.size()) << "trial " << trial;
        ASSERT_EQ(path.size(), distance + 1) << "trial " << trial;
        for (size_t i = 0; i < source; ++i)
            EXPECT_TRUE(edge(path[i + 1], path[i])) << "trial " << trial;
        for (size_t i = source + 1; i < path.size(); ++i)
            EXPECT_TRUE(edge(i == source + 1 ? path.front() : path[i - 1], path[i])) << "trial " << trial;
        EXPECT_TRUE(targets.contains(std::span<const ygg::Value>(ListGraph::bytes(source + 1 < path.size() ? path.back() : path.front()))));
        ++paths;
        chains += source + 1 < path.size();
    }
    EXPECT_GT(paths, 10);
    EXPECT_GT(chains, 0);
}

INSTANTIATE_TEST_SUITE_P(Seeds, RelationalMinDistance, testing::Range(1u, 9u));

}  // namespace
