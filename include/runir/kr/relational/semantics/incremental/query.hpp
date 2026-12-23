// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_SEMANTICS_INCREMENTAL_QUERY_HPP_
#define RUNIR_KR_RELATIONAL_SEMANTICS_INCREMENTAL_QUERY_HPP_

#include "runir/kr/relational/semantics/incremental/generic_join.hpp"
#include "runir/kr/relational/semantics/incremental/join.hpp"
#include "runir/kr/relational/semantics/incremental/projection.hpp"
#include "runir/kr/relational/semantics/incremental/semijoin.hpp"
#include "runir/kr/relational/semantics/query_evaluation.hpp"
#include "runir/kr/relational/semantics/relation_view.hpp"

#include <boost/mp11.hpp>
#include <ranges>
#include <type_traits>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace runir::kr::relational::incremental
{
class QueryEvaluator;

namespace detail
{
struct QueryValue
{
    urd::handle<ygg::FreeScratchRelation> m_result;
    features::incremental::Delta<features::RelationTag> m_delta;

    QueryValue(ygg::FreeScratchRelations& scratch, std::span<const ygg::ColumnLayout> columns) : m_result(scratch.draw(columns)), m_delta(scratch, columns) {}

    [[nodiscard]] ygg::FreeRelationBuilderView result() const { return m_result->view(); }

    [[nodiscard]] const auto& delta() const noexcept { return m_delta; }

    [[nodiscard]] size_t memory_usage() const { return urd::memory_usage(m_result->relation) + m_delta.memory_usage(); }

    /// Adds the row to the result and delta where `present` and absent, removes it where not `present` and present: a
    /// row's values (a stored row's, or contiguous).
    template<ygg::RowValues R>
    void set(const R& row, bool present)
    {
        const bool held = m_result->view().contains(row);
        if (present && !held)
        {
            m_result->insert(row);
            m_delta.added->insert(row);
        }
        else if (!present && held)
        {
            m_delta.removed->insert(row);
            m_result->erase(row);
        }
    }
};

/// How a query node of one operator is maintained: its state, built from the operation,
/// initialized from the operands' results, and updated from their exact deltas. The
/// evaluator provides result(query) and delta(query). Stateless operators keep only a value.
/// Child deltas are exact by construction, so updates skip validation.
template<typename Tag>
struct NodeRules
{
    using State = QueryValue;

    static State make(ygg::FreeScratchRelations& scratch, QueryView<Tag> operation) { return State(scratch, operation.columns()); }

    template<RelationViewRange R, std::same_as<QueryEvaluator> Graph>
    static void initialize(State& state, QueryView<Tag> operation, const Graph& graph, const R& bindings, Workspace&)
    {
        state.m_delta.clear();
        relational::detail::evaluate_stateless(operation, bindings, [&](QueryView<> query) { return graph.result(query); }, *state.m_result);
    }

    template<RelationDeltaRange R, std::same_as<QueryEvaluator> Graph>
    static void update(State& state, QueryView<Tag> operation, const Graph& graph, const R& changes, Workspace&)
    {
        state.m_delta.clear();
        if constexpr (std::same_as<Tag, QueryEmptyTag>)
            return;
        else if constexpr (std::same_as<Tag, QueryUnionTag> || std::same_as<Tag, QueryDifferenceTag>)
        {
            const auto left_operand = graph.result(operation.left_operand());
            const auto right_operand = graph.result(operation.right_operand());
            const auto reconcile = [&](const auto& rows)
            {
                for (const auto& held : rows.rows())
                    ygg::with_values(held,
                                     [&](const auto& row)
                                     {
                                         const bool present = std::same_as<Tag, QueryUnionTag> ? left_operand.contains(row) || right_operand.contains(row) :
                                                                                                 left_operand.contains(row) && !right_operand.contains(row);
                                         state.set(row, present);
                                     });
            };
            for_each_child(operation,
                           [&](QueryView<> child)
                           {
                               const auto [added, removed] = graph.delta(child).change();
                               reconcile(added);
                               reconcile(removed);
                           });
        }
        else
        {
            const auto apply = [&](const auto& rows, bool present)
            {
                for (const auto& held : rows.rows())
                    ygg::with_values(held,
                                     [&](const auto& row)
                                     {
                                         if constexpr (std::same_as<Tag, QuerySelectEqualTag> || std::same_as<Tag, QuerySelectValueTag>)
                                             if (!relational::detail::query_accepts(operation, row))
                                                 return;
                                         state.set(row, present);
                                     });
            };
            if constexpr (std::same_as<Tag, QueryInputTag>)
            {
                const auto& [added, removed] = changes[operation.input_slot()];
                apply(removed, false);
                apply(added, true);
            }
            else
            {
                const auto [added, removed] = graph.delta(operation.operand()).change();
                apply(removed, false);
                apply(added, true);
            }
        }
    }
};

template<>
struct NodeRules<QueryProjectTag>
{
    using State = ProjectionEvaluator;

    static State make(ygg::FreeScratchRelations& scratch, QueryView<QueryProjectTag> operation) { return State(scratch, operation.plan()); }

    template<RelationViewRange R, std::same_as<QueryEvaluator> Graph>
    static void initialize(State& state, QueryView<QueryProjectTag> operation, const Graph& graph, const R&, Workspace& workspace)
    { state.initialize(graph.result(operation.operand()), workspace); }

    template<RelationDeltaRange R, std::same_as<QueryEvaluator> Graph>
    static void update(State& state, QueryView<QueryProjectTag> operation, const Graph& graph, const R&, Workspace& workspace)
    { state.apply(graph.delta(operation.operand()).change(), workspace); }
};

template<>
struct NodeRules<QueryJoinTag>
{
    using State = JoinEvaluator;

    static State make(ygg::FreeScratchRelations& scratch, QueryView<QueryJoinTag> operation) { return State(scratch, operation.plan()); }

    template<RelationViewRange R, std::same_as<QueryEvaluator> Graph>
    static void initialize(State& state, QueryView<QueryJoinTag> operation, const Graph& graph, const R&, Workspace& workspace)
    { state.initialize(graph.result(operation.left_operand()), graph.result(operation.right_operand()), workspace); }

    template<RelationDeltaRange R, std::same_as<QueryEvaluator> Graph>
    static void update(State& state, QueryView<QueryJoinTag> operation, const Graph& graph, const R&, Workspace& workspace)
    { state.apply(graph.delta(operation.left_operand()).change(), graph.delta(operation.right_operand()).change(), workspace); }
};

template<typename Tag>
    requires(std::same_as<Tag, QuerySemijoinTag> || std::same_as<Tag, QueryAntijoinTag>)
struct NodeRules<Tag>
{
    using State = SemijoinEvaluator;

    static State make(ygg::FreeScratchRelations& scratch, QueryView<Tag> operation)
    { return State(scratch, operation.plan(), std::same_as<Tag, QueryAntijoinTag>); }

    template<RelationViewRange R, std::same_as<QueryEvaluator> Graph>
    static void initialize(State& state, QueryView<Tag> operation, const Graph& graph, const R&, Workspace&)
    { state.initialize(graph.result(operation.left_operand()), graph.result(operation.right_operand())); }

    template<RelationDeltaRange R, std::same_as<QueryEvaluator> Graph>
    static void update(State& state, QueryView<Tag> operation, const Graph& graph, const R&, Workspace&)
    { state.apply(graph.delta(operation.left_operand()).change(), graph.delta(operation.right_operand()).change()); }
};

template<>
struct NodeRules<QueryGenericJoinTag>
{
    using State = GenericJoinEvaluator;

    static State make(ygg::FreeScratchRelations& scratch, QueryView<QueryGenericJoinTag> operation) { return State(scratch, operation.plan()); }

    template<RelationViewRange R, std::same_as<QueryEvaluator> Graph>
    static void initialize(State& state, QueryView<QueryGenericJoinTag> operation, const Graph& graph, const R&, Workspace&)
    {
        state.initialize(operation.inputs() | std::views::transform([&](QueryView<> input) { return graph.result(input.index()); }));
    }

    template<RelationDeltaRange R, std::same_as<QueryEvaluator> Graph>
    static void update(State& state, QueryView<QueryGenericJoinTag> operation, const Graph& graph, const R&, Workspace&)
    {
        state.apply(operation.inputs() | std::views::transform([&](QueryView<> input) { return graph.delta(input.index()).change(); }));
    }
};

/// The node of one operator; the tag keeps the states of different operators distinct.
template<typename Tag>
struct QueryNode
{
    typename NodeRules<Tag>::State state;
};
}  // namespace detail

/// Maintains a prepared DAG from exact input deltas. Shared nodes update once.
/// initialize() borrows inputs only during the call; update() receives actual,
/// disjoint added/removed sets. Reversing every pair undoes a complete batch.
/// Input validation leaves results intact; execution failures require initialize(). Its relations are drawn from scratch
/// relations, which must outlive it.
class QueryEvaluator
{
    using NodeId = urd::index<Query<>>;
    template<typename Tag>
    using Rules = detail::NodeRules<Tag>;
    using Node = boost::mp11::mp_apply<std::variant, boost::mp11::mp_transform<detail::QueryNode, QueryConstructorTags>>;
    QueryPlan m_plan;
    urd::Store<urd::sequence<Node, NodeId>> m_nodes;
    Workspace m_workspace;
    urd::Store<urd::sequence<const ygg::FreeRelationRepository*>> m_contexts;  ///< what its results and deltas are read through
    bool m_initialized = false;

    template<typename>
    friend struct detail::NodeRules;

    [[nodiscard]] ygg::FreeRelationBuilderView result(NodeId id) const
    {
        return std::visit([](const auto& node) -> ygg::FreeRelationBuilderView { return node.state.result(); }, m_nodes[id]);
    }

    [[nodiscard]] ygg::FreeRelationBuilderView result(QueryView<> query) const { return result(query.index()); }

    [[nodiscard]] const features::incremental::Delta<features::RelationTag>& delta(NodeId id) const
    {
        return std::visit([](const auto& node) -> const features::incremental::Delta<features::RelationTag>& { return node.state.delta(); }, m_nodes[id]);
    }

    [[nodiscard]] const features::incremental::Delta<features::RelationTag>& delta(QueryView<> query) const { return delta(query.index()); }

    /// Whether an input reads one of its results or deltas.
    template<ygg::RelationViewConcept<ygg::Schema> V>
    [[nodiscard]] bool is_internal(const V& input) const
    {
        return std::ranges::any_of(m_contexts, [&](const auto* context) { return &input.context() == context; });
    }

public:
    /// Its relations are drawn from `scratch`, which must outlive it.
    QueryEvaluator(ygg::FreeScratchRelations& scratch, QueryPlan plan) : m_plan(std::move(plan))
    {
        m_nodes.reserve(m_plan.node_count());
        for (size_t i = 0; i < m_plan.node_count(); ++i)
            std::visit([&]<typename Tag>(QueryView<Tag> operation)
                       { m_nodes.emplace_back(std::in_place_type<detail::QueryNode<Tag>>, Rules<Tag>::make(scratch, operation)); },
                       m_plan[NodeId(ygg::to_uint_t(i))].variant());
    }

    template<RelationViewRange R>
    void initialize(const R& bindings)
    {
        relational::detail::validate_bindings(m_plan, bindings, [&](const auto& input) { return is_internal(input); });
        m_initialized = false;
        for (size_t i = 0; i < m_nodes.size(); ++i)
            std::visit(
                [&]<typename Tag>(QueryView<Tag> operation)
                {
                    Rules<Tag>::initialize(std::get<detail::QueryNode<Tag>>(m_nodes[NodeId(ygg::to_uint_t(i))]).state, operation, *this, bindings, m_workspace);
                },
                m_plan[NodeId(ygg::to_uint_t(i))].variant());
        // Its relations stay where they are, including after a failed update.
        m_contexts.clear();
        for (size_t i = 0; i < m_nodes.size(); ++i)
        {
            const NodeId id(ygg::to_uint_t(i));
            m_contexts.push_back(&result(id).context());
            m_contexts.push_back(&delta(id).added->rows);
            m_contexts.push_back(&delta(id).removed->rows);
        }
        m_initialized = true;
    }

    template<RelationDeltaRange R>
    void update(const R& changes)
    {
        detail::require_initialized(m_initialized);
        // Validate the whole external batch before changing any input baseline.
        for (size_t i = 0; i < m_plan.node_count(); ++i)
        {
            const auto query = m_plan[NodeId(ygg::to_uint_t(i))];
            if (!is<QueryInputTag>(query))
                continue;
            const auto slot = as<QueryInputTag>(query).input_slot();
            if (slot >= std::ranges::size(changes))
                throw std::invalid_argument("Incremental query: missing input delta.");
            const auto& [added, removed] = changes[slot];
            detail::require_delta(added, removed, columns_of(query));
            if (is_internal(added) || is_internal(removed))
                throw std::invalid_argument("Incremental query: input aliases evaluator storage.");
            const auto baseline = result(query);
            const auto in_baseline = [&](const auto& held) { return ygg::with_values(held, [&](const auto& values) { return baseline.contains(values); }); };
            for (const auto& held : added.rows())
                if (in_baseline(held))
                    throw std::invalid_argument("Incremental query: added row is already present.");
            for (const auto& held : removed.rows())
                if (!in_baseline(held))
                    throw std::invalid_argument("Incremental query: removed row is absent.");
        }
        m_initialized = false;
        for (size_t i = 0; i < m_nodes.size(); ++i)
            std::visit(
                [&]<typename Tag>(QueryView<Tag> operation)
                { Rules<Tag>::update(std::get<detail::QueryNode<Tag>>(m_nodes[NodeId(ygg::to_uint_t(i))]).state, operation, *this, changes, m_workspace); },
                m_plan[NodeId(ygg::to_uint_t(i))].variant());
        m_initialized = true;
    }

    [[nodiscard]] ygg::FreeRelationBuilderView result(size_t root = 0) const&
    {
        detail::require_initialized(m_initialized);
        if (root >= m_plan.root_count())
            throw std::out_of_range("Incremental query: invalid root.");
        return result(m_plan.roots()[root]);
    }

    [[nodiscard]] ygg::FreeRelationBuilderView result(size_t = 0) const&& = delete;

    [[nodiscard]] const features::incremental::Delta<features::RelationTag>& delta(size_t root = 0) const&
    {
        detail::require_initialized(m_initialized);
        if (root >= m_plan.root_count())
            throw std::out_of_range("Incremental query: invalid root.");
        return delta(m_plan.roots()[root]);
    }

    [[nodiscard]] const features::incremental::Delta<features::RelationTag>& delta(size_t = 0) const&& = delete;

    /// Retained runtime storage; excludes the immutable query plan.
    [[nodiscard]] size_t memory_usage() const
    {
        size_t result = m_workspace.memory_usage() + urd::memory_usage(m_contexts);
        // get_if rather than std::visit, which throws for a valueless variant; nodes are never valueless.
        const auto node_usage = []<typename... Nodes>(const std::variant<Nodes...>& node)
        { return ((std::get_if<Nodes>(&node) ? std::get_if<Nodes>(&node)->state.memory_usage() : size_t { 0 }) + ...); };
        for (const auto& node : m_nodes)
            result += node_usage(node);
        return result;
    }
};
}  // namespace runir::kr::relational::incremental
#endif
