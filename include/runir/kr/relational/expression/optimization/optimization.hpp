// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_OPTIMIZATION_OPTIMIZATION_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_OPTIMIZATION_OPTIMIZATION_HPP_

#include "runir/kr/relational/expression/syntax/query_view.hpp"
#include "runir/kr/relational/expression/syntax/query_view.hpp"
#include "runir/kr/relational/expression/syntax/repository.hpp"

#include <cstddef>
#include <fmt/format.h>
#include <optional>
#include <runir/kr/relational/optimization/optimization.hpp>
#include <tuple>
#include <urd/repr/maps/std_map.hpp>
#include <urd/repr/maps/unordered_flat_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/values/indexed.hpp>
#include <urd/repr/values/unordered_flat_set.hpp>
#include <urd/store.hpp>
#include <utility>
#include <yggdrasil/diagnostics/warnings.hpp>

namespace runir::kr::relational::expression
{

/// Measured sizes of query leaves (atomic state and goal scans, inputs), keyed by leaf query.
struct QueryStatistics
{
    std::optional<size_t> objects;
    urd::Store<urd::map<QueryView<>, runir::kr::relational::RelationStatistics>> leaves;
};

/// The leaves of a query: the input slots of its translation (atomic queries and inputs), each distinct leaf once.
urd::Store<urd::sequence<QueryView<>>> leaves_of(QueryView<> query);

/// Optimizes queries with the plan layer's optimizer (runir::kr::relational::optimize): a query is translated, planned
/// and lowered back into the repository. Results are memoized, so queries optimized by one optimizer share rewritten
/// subqueries.
class QueryOptimizer
{
public:
    /// statistics must outlive the optimizer; empty statistics plan every join block structurally.
    QueryOptimizer(Repository& repository, const QueryStatistics& statistics) : m_repository(&repository), m_statistics(&statistics) {}

    QueryView<> optimize(QueryView<> query) { return optimize(query, std::nullopt); }

private:
    using Labels = urd::Store<urd::sequence<urd::index<ygg::Column>>>;

    /// Optimizes a query for its evaluation; with required labels, only those columns of its result are used.
    QueryView<> optimize(QueryView<> query, const std::optional<Labels>& required, runir::kr::relational::Evaluation evaluation = runir::kr::relational::Evaluation::full);

    Repository* m_repository;
    const QueryStatistics* m_statistics;
    /// Optimized queries, by query, required labels and evaluation.
    urd::Store<urd::map<std::tuple<QueryView<>, std::optional<Labels>, runir::kr::relational::Evaluation>, QueryView<>>> m_optimized;
};

/// Measures fixed query leaves one sample state at a time. Each add evaluates every leaf in one state, so a caller may
/// drop that state's evaluation right after it: memory stays bounded by one state however many are sampled. The
/// statistics are means over samples and do not depend on their order.
class QueryStatisticsSampler
{
public:
    explicit QueryStatisticsSampler(urd::Store<urd::sequence<QueryView<>>> leaves) : m_leaves(std::move(leaves)) {}

    /// Adds one sample: the state's number of objects and `evaluate(leaf, add)` for every leaf, which calls `add(relation)`
    /// with the leaf's rows in the state.
    template<typename Evaluate>
    void add(std::size_t objects, Evaluate&& evaluate)
    {
        m_objects = m_objects ? std::max(*m_objects, objects) : objects;  // none until the first sample
        for (const auto leaf : m_leaves)
            evaluate(leaf, [&](const auto& relation) { m_accumulator.add(leaf, relation); });
    }

    /// Averages each leaf's row and per-column distinct counts over the added states. The plan is fixed across states,
    /// so the statistics describe a typical state. Leaves empty in every sample keep a size of zero and are reported in
    /// warnings; without samples, the statistics are empty.
    QueryStatistics finish(ygg::diagnostics::Warnings& warnings) const
    {
        auto result = QueryStatistics();
        if (!m_objects)
            return result;
        result.objects = m_objects;
        result.leaves = m_accumulator.finish(warnings, [](QueryView<> leaf) { return fmt::format("{}", leaf); });
        return result;
    }

    [[nodiscard]] const urd::Store<urd::sequence<QueryView<>>>& leaves() const noexcept { return m_leaves; }

private:
    urd::Store<urd::sequence<QueryView<>>> m_leaves;
    runir::kr::relational::StatisticsAccumulator<QueryView<>> m_accumulator;
    std::optional<size_t> m_objects;
};

/// Collects the leaves of the added queries, each once.
class QueryStatisticsCollector
{
public:
    void add(QueryView<> query)
    {
        if (!m_visited.insert(query).second)
            return;
        for (const auto leaf : leaves_of(query))
            m_leaves.insert(leaf);
    }

    /// A sampler for the collected leaves, to measure sample states one at a time.
    [[nodiscard]] QueryStatisticsSampler sampler() const
    { return QueryStatisticsSampler(urd::Store<urd::sequence<QueryView<>>>(m_leaves.begin(), m_leaves.end())); }

private:
    urd::Store<urd::set<QueryView<>>> m_visited;
    urd::Store<urd::set<QueryView<>>, urd::insertion_ordered> m_leaves { urd::layer { 0 } };
};

}  // namespace runir::kr::relational::expression

#endif
