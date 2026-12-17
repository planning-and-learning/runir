// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_EVALUATION_DECL_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_EVALUATION_DECL_HPP_

#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/description_logic/semantics/incremental/declarations.hpp"
#include "runir/kr/description_logic/semantics/incremental/delta.hpp"
#include "runir/kr/description_logic/semantics/incremental/evaluation_detail.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"

#include <algorithm>
#include <concepts>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <optional>
#include <ranges>
#include <runir/kr/relational/semantics/incremental/delta.hpp>
#include <runir/kr/relational/semantics/relation_view.hpp>
#include <span>
#include <stdexcept>
#include <tuple>
#include <tyr/planning/declarations.hpp>
#include <urd/repr/maps/postings.hpp>
#include <urd/repr/maps/unordered_flat_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace runir::kr::description_logic::semantics::incremental
{

/// Prepared dependency graph shared by any number of feature roots: the interned nodes, which hold their results,
/// in topological order (children precede their consumers), and the resources they share. It has no notion of
/// states; IncrementalEvaluation schedules the nodes.
/// The task and expression repositories must outlive this graph. Indices belong to this graph. Result views borrow
/// it and its task repository; mutation invalidates iterators, and moving the graph invalidates borrowed views.
template<tyr::TaskKind Kind>
class EvaluationGraph
{
    template<tyr::TaskKind>
    friend class IncrementalEvaluation;
    friend class detail::GraphBuilder<Kind>;

    /// The storage the nodes' denotations draw their words from, and the denotation repository they are read through
    /// (over the task's planning repository); behind pointers, so they stay where they are when the graph moves.
    std::unique_ptr<RecordStorage> m_records = std::make_unique<RecordStorage>();
    std::unique_ptr<DenotationRepository> m_denotations;
    urd::Store<urd::sequence<std::variant<detail::FeatureNode<Kind, ConceptTag>,
                                          detail::FeatureNode<Kind, RoleTag>>>>
        m_nodes;
    /// The node of each prepared expression.
    template<CategoryTag Category>
    using FeatureNodeIndices = urd::Store<urd::map<ConstructorView<Category>, EvaluationIndex<Category>>>;
    std::tuple<FeatureNodeIndices<ConceptTag>, FeatureNodeIndices<RoleTag>> m_feature_nodes;
    detail::SetOperationWorkspace m_set_workspace;

    template<CategoryTag Category>
    [[nodiscard]] const auto& node(EvaluationIndex<Category> index) const
    { return std::get<detail::FeatureNode<Kind, Category>>(m_nodes.at(static_cast<ygg::uint_t>(index.value))); }

    template<CategoryTag Category>
    std::optional<EvaluationIndex<Category>> find_node(ConstructorView<Category> expression) const;

    template<CategoryTag Category>
    EvaluationIndex<Category> prepare(ConstructorView<Category> expression);

    template<CategoryTag Category>
    EvaluationIndex<Category> prepare(ConstructorView<Category> expression, urd::Store<urd::sequence<ygg::uint_t>>& dependencies)
    {
        const auto index = prepare(expression);
        dependencies.push_back(static_cast<ygg::uint_t>(index.value));
        return index;
    }

public:
    EvaluationGraph(const tyr::planning::Task<Kind>& task, std::span<const EvaluationRoot> roots);

    EvaluationGraph(const tyr::planning::Task<Kind>& task, std::initializer_list<EvaluationRoot> roots) :
        EvaluationGraph(task, std::span<const EvaluationRoot>(roots.begin(), roots.size()))
    {
    }

    ~EvaluationGraph();
    EvaluationGraph(const EvaluationGraph&) = delete;
    EvaluationGraph& operator=(const EvaluationGraph&) = delete;
    EvaluationGraph(EvaluationGraph&&) noexcept;
    EvaluationGraph& operator=(EvaluationGraph&&) noexcept;

    /// Resolve a prepared root or shared child once; retain its index for evaluation.
    template<CategoryTag Category>
    [[nodiscard]] EvaluationIndex<Category> index(ConstructorView<Category> expression) const;

    [[nodiscard]] size_t node_count() const noexcept;

    /// The results and changes of nodes, read by evaluators from their children (brought to the current state first,
    /// see IncrementalEvaluation).
    template<CategoryTag Category>
    [[nodiscard]] DenotationBuilderView<Category> result(EvaluationIndex<Category> index) const;
    template<ConceptOrRoleTag Category>
    [[nodiscard]] const features::incremental::Delta<Category>& change(EvaluationIndex<Category> index) const;
    template<ConceptOrRoleTag Category>
    [[nodiscard]] size_t cardinality(EvaluationIndex<Category> index) const;

    /// The task's planning repository, which the denotation repository nests.
    [[nodiscard]] const tyr::formalism::Repository& repository() const { return *m_denotations->template pointer<tyr::formalism::Repository>(); }

    [[nodiscard]] RecordStorage& records() noexcept { return *m_records; }

    [[nodiscard]] const DenotationRepository& denotations() const noexcept { return *m_denotations; }

    detail::SetOperationWorkspace& set_workspace() noexcept { return m_set_workspace; }
};

namespace detail
{
/// The build interface of an EvaluationGraph, handed to a node while it is constructed: prepares (or finds) the
/// node's children and records them as its dependencies.
template<tyr::TaskKind Kind>
class GraphBuilder
{
    EvaluationGraph<Kind>* m_graph;

public:
    explicit GraphBuilder(EvaluationGraph<Kind>& graph) noexcept : m_graph(&graph) {}

    template<CategoryTag Category>
    EvaluationIndex<Category> prepare(ConstructorView<Category> expression)
    { return m_graph->prepare(expression); }

    template<CategoryTag Category>
    EvaluationIndex<Category> prepare(ConstructorView<Category> expression, urd::Store<urd::sequence<ygg::uint_t>>& dependencies)
    { return m_graph->prepare(expression, dependencies); }
};
}  // namespace detail

/// The handle of one state's evaluation, and the only way to read its results: the state's inputs (Context) and the
/// transition into it, which must outlive the handle. A handle is stale once its IncrementalEvaluation entered
/// another state; moving that evaluation invalidates it.
template<tyr::TaskKind Kind, StateEvaluationContextConcept<Kind> Context>
class StateEvaluation;

/// Demand-driven evaluation of an EvaluationGraph over a sequence of states. Each node records the epoch (entered
/// state) it was last evaluated in, a verifying trace as in build systems (Mokhov, Mitchell & Peyton Jones, "Build
/// Systems à la Carte", ICFP 2018), and nodes are brought up to date only when demanded, as in Adapton (Hammer et al.,
/// "Adapton: Composable, Demand-Driven Incremental Computation", PLDI 2014). Demanding a node first brings its children
/// up to date. A node evaluated in the previous epoch whose children all hold the exact delta of this transition is
/// updated from that delta (the evaluators' delta rules); otherwise it is initialized from the state's inputs. Nodes
/// not demanded for two or more epochs are thus initialized again rather than replaying the skipped deltas. A node
/// whose evaluation throws is initialized on its next demand. Whether a node was updated from the delta is observable:
/// StateEvaluation::delta() throws otherwise.
template<tyr::TaskKind Kind>
class IncrementalEvaluation
{
    template<tyr::TaskKind K, StateEvaluationContextConcept<K> C>
    friend class StateEvaluation;

    struct NodeState
    {
        uint64_t epoch = 0;      ///< The epoch the node was last evaluated in; 0 if never, or its last evaluation failed.
        bool has_delta = false;  ///< Updated from the transition delta, so its delta is exact.
    };

    EvaluationGraph<Kind> m_graph;
    urd::Store<urd::sequence<NodeState>> m_nodes;
    uint64_t m_epoch = 0;
    bool m_transition = false;  ///< m_epoch was entered from the previous one by a delta.

    template<StateEvaluationContextConcept<Kind> Context>
    void require_task(const Context& context) const
    {
        if (&*context.state().context().task()->repository() != &m_graph.repository())
            throw std::invalid_argument("Incremental evaluation: graph belongs to a different task.");
    }

    void require_exact(ygg::uint_t index) const
    {
        if (!m_nodes[index].has_delta)
            throw std::logic_error("Incremental evaluation: exact deltas exist only for results updated from the state's delta.");
    }

    template<StateEvaluationContextConcept<Kind> Context>
    StateEvaluation<Kind, Context> next(Context context, const StateDelta* delta, runir::kr::relational::Workspace* workspace)
    {
        ++m_epoch;
        m_transition = delta != nullptr;
        return StateEvaluation<Kind, Context>(*this, std::move(context), delta, workspace);
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void demand(ygg::uint_t index, Context& context, const StateDelta* delta, runir::kr::relational::Workspace* workspace);

public:
    IncrementalEvaluation(const tyr::planning::Task<Kind>& task, std::span<const EvaluationRoot> roots) : m_graph(task, roots), m_nodes(m_graph.node_count()) {}

    IncrementalEvaluation(const tyr::planning::Task<Kind>& task, std::initializer_list<EvaluationRoot> roots) :
        IncrementalEvaluation(task, std::span<const EvaluationRoot>(roots.begin(), roots.size()))
    {
    }

    ~IncrementalEvaluation();
    IncrementalEvaluation(IncrementalEvaluation&&) = default;
    IncrementalEvaluation& operator=(IncrementalEvaluation&&) = default;
    IncrementalEvaluation(const IncrementalEvaluation&) = delete;
    IncrementalEvaluation& operator=(const IncrementalEvaluation&) = delete;

    [[nodiscard]] const EvaluationGraph<Kind>& graph() const noexcept { return m_graph; }

    /// Enters a state unrelated to the previous one: every demanded node is initialized.
    template<StateEvaluationContextConcept<Kind> Context>
    StateEvaluation<Kind, Context> enter(Context context)
    {
        require_task(context);
        return next(std::move(context), nullptr, nullptr);
    }

    /// Enters the state reached from the previous one by `delta`.
    template<StateEvaluationContextConcept<Kind> Context>
    StateEvaluation<Kind, Context> enter(Context context, const StateDelta& delta, runir::kr::relational::Workspace& workspace)
    {
        require_task(context);
        return next(std::move(context), &delta, &workspace);
    }

    /// Continues the current state, keeping what it evaluated. `delta` must be the one the state was entered by; it
    /// is ignored if the state was entered without one.
    template<StateEvaluationContextConcept<Kind> Context>
    StateEvaluation<Kind, Context> resume(Context context, const StateDelta& delta, runir::kr::relational::Workspace& workspace)
    {
        require_task(context);
        if (m_epoch == 0)
            throw std::logic_error("Incremental evaluation: enter a state before resuming it.");
        return StateEvaluation<Kind, Context>(*this, std::move(context), m_transition ? &delta : nullptr, &workspace);
    }

private:
    /// Results of nodes evaluated in the current state, read through StateEvaluation, which demands them first.
    template<CategoryTag Category>
    [[nodiscard]] DenotationBuilderView<Category> result(EvaluationIndex<Category> index) const
    { return m_graph.result(index); }

    template<ConceptOrRoleTag Category>
    [[nodiscard]] size_t size(EvaluationIndex<Category> index) const
    { return m_graph.cardinality(index); }

    /// Changes of nodes updated from the transition into the current state.
    template<ConceptOrRoleTag Category>
    [[nodiscard]] const features::incremental::Delta<Category>& delta(EvaluationIndex<Category> index) const
    {
        require_exact(static_cast<ygg::uint_t>(index.value));
        return m_graph.change(index);
    }

    /// Whether a node of the current state was updated from the transition, so that its delta is exact.
    [[nodiscard]] bool exact(ygg::uint_t index) const noexcept { return m_nodes[index].has_delta; }
};

template<tyr::TaskKind Kind, StateEvaluationContextConcept<Kind> Context>
class StateEvaluation
{
    IncrementalEvaluation<Kind>* m_evaluation;
    uint64_t m_epoch;
    Context m_context;
    const StateDelta* m_delta;  ///< The transition into the state, if known.
    runir::kr::relational::Workspace* m_workspace;

    friend class IncrementalEvaluation<Kind>;

    StateEvaluation(IncrementalEvaluation<Kind>& evaluation, Context context, const StateDelta* delta, runir::kr::relational::Workspace* workspace) :
        m_evaluation(&evaluation),
        m_epoch(evaluation.m_epoch),
        m_context(std::move(context)),
        m_delta(delta),
        m_workspace(workspace)
    {
    }

    IncrementalEvaluation<Kind>& current(ygg::uint_t index)
    {
        if (m_epoch != m_evaluation->m_epoch)
            throw std::logic_error("Incremental evaluation: this state evaluation is stale.");
        m_evaluation->demand(index, m_context, m_delta, m_workspace);
        return *m_evaluation;
    }

public:
    [[nodiscard]] const EvaluationGraph<Kind>& graph() const noexcept { return m_evaluation->graph(); }

    [[nodiscard]] const Context& context() const noexcept { return m_context; }

    /// The inputs as the feature hub binds them: those its graph reads are bound and converted when it is made.
    auto& inputs() noexcept { return m_context.inputs(); }

    template<CategoryTag Category>
    DenotationBuilderView<Category> evaluate(EvaluationIndex<Category> index)
    { return current(static_cast<ygg::uint_t>(index.value)).result(index); }

    template<ConceptOrRoleTag Category>
    size_t size(EvaluationIndex<Category> index)
    { return current(static_cast<ygg::uint_t>(index.value)).size(index); }

    template<ConceptOrRoleTag Category>
    const features::incremental::Delta<Category>& delta(EvaluationIndex<Category> index)
    { return current(static_cast<ygg::uint_t>(index.value)).delta(index); }

    /// Whether a node, brought up to date, was updated from the transition into this state: its delta() exists only
    /// then.
    template<typename Index>
    bool exact(Index index)
    { return current(static_cast<ygg::uint_t>(index.value)).exact(static_cast<ygg::uint_t>(index.value)); }
};

}  // namespace runir::kr::description_logic::semantics::incremental

#endif
