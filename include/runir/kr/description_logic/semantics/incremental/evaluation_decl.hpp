// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_EVALUATION_DECL_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_EVALUATION_DECL_HPP_

#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/description_logic/semantics/incremental/declarations.hpp"
#include "runir/kr/description_logic/semantics/incremental/evaluation_detail.hpp"
#include "runir/kr/description_logic/semantics/incremental/state_delta.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"
#include "runir/kr/features/semantics/evaluation_state.hpp"

#include <algorithm>
#include <concepts>
#include <cstdint>
#include <memory>
#include <optional>
#include <ranges>
#include <runir/kr/relational/semantics/incremental/delta.hpp>
#include <runir/kr/relational/semantics/relation_view.hpp>
#include <span>
#include <stdexcept>
#include <tuple>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <type_traits>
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

    /// The scratch relations the nodes' denotations are drawn from, and the denotation repository over the task's
    /// planning repository; behind pointers, so they stay where they are when the graph moves.
    std::unique_ptr<ygg::FreeScratchRelations> m_scratch = std::make_unique<ygg::FreeScratchRelations>();
    std::shared_ptr<const tyr::formalism::Repository> m_repository;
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
    [[nodiscard]] ygg::FreeRelationBuilderView result(EvaluationIndex<Category> index) const;
    template<ConceptOrRoleTag Category>
    [[nodiscard]] const features::incremental::Delta<features::RelationTag>& change(EvaluationIndex<Category> index) const;
    template<ConceptOrRoleTag Category>
    [[nodiscard]] size_t cardinality(EvaluationIndex<Category> index) const;

    /// The task's planning repository, which the denotation repository nests.
    [[nodiscard]] const tyr::formalism::Repository& repository() const { return *m_repository; }

    [[nodiscard]] ygg::FreeScratchRelations& scratch() noexcept { return *m_scratch; }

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

/// Demand-driven evaluation of an EvaluationGraph over a sequence of states, those of a kind of context's
/// features::EvaluationState (its epochs; Delta mode keeps changes from one to the next). Each node records the epoch
/// it was last evaluated in (a features::Stamp), a verifying trace as in build systems (Mokhov, Mitchell & Peyton Jones, "Build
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

    EvaluationGraph<Kind> m_graph;
    /// Per node: the epoch it was last evaluated in (0 if never, or its last evaluation failed), and whether it was
    /// updated from the transition delta, so that its delta is exact.
    urd::Store<urd::sequence<features::Stamp>> m_nodes;
    const features::EvaluationState* m_state;
    /// A copy of the state entered last (Delta mode): the entered state may be a builder view of scratch storage. Its
    /// parts are its own (on the heap), not a repository's: the states entered may come from repositories this
    /// evaluation outlives.
    tyr::planning::StateBuilder<Kind> m_entered_state = owned_state_builder();
    StateDelta m_delta;  ///< The transition into the state entered last, where it is exact.
    features::Stamp m_entered;  ///< When a state was entered last, and whether by m_delta.

    static tyr::planning::StateBuilder<Kind> owned_state_builder()
    {
        auto state = tyr::planning::StateBuilder<Kind> {};
        const auto own = [](auto& part)
        {
            using Part = std::remove_cvref_t<decltype(urd::built(part))>;
            urd::builder_of(part, [] { return urd::make_owned<Part>(); });
        };
        own(state.fact_storage);
        own(state.atom_storage);
        own(state.numeric_storage);
        own(state.timeline);
        return state;
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void require_task(const Context& context) const
    {
        if (&*context.state().context().task()->repository() != &m_graph.repository())
            throw std::invalid_argument("Incremental evaluation: graph belongs to a different task.");
    }

    void require_exact(ygg::uint_t index) const
    {
        if (!m_nodes[index].exact)
            throw std::logic_error("Incremental evaluation: exact deltas exist only for results updated from the state's delta.");
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void demand(ygg::uint_t index, Context& context, const StateDelta* delta);

public:
    /// Over the states of `state`, which outlives it.
    IncrementalEvaluation(const tyr::planning::Task<Kind>& task, std::span<const EvaluationRoot> roots, const features::EvaluationState& state) :
        m_graph(task, roots),
        m_nodes(m_graph.node_count()),
        m_state(&state)
    {
    }

    ~IncrementalEvaluation();
    IncrementalEvaluation(IncrementalEvaluation&&) = default;
    IncrementalEvaluation& operator=(IncrementalEvaluation&&) = default;
    IncrementalEvaluation(const IncrementalEvaluation&) = delete;
    IncrementalEvaluation& operator=(const IncrementalEvaluation&) = delete;

    [[nodiscard]] const EvaluationGraph<Kind>& graph() const noexcept { return m_graph; }

    /// The states it evaluates over.
    [[nodiscard]] const features::EvaluationState& state() const noexcept { return *m_state; }

    /// Evaluates in the context's state, the current one of its EvaluationState: entered once per state, from the delta
    /// of the transition from the state entered right before (its atom changes, and its inputs, each of which knows its
    /// change or its value) where the EvaluationState keeps changes (Delta mode); otherwise every demanded node is
    /// initialized (Full mode). Nodes evaluated in the current state are kept.
    template<StateEvaluationContextConcept<Kind> Context>
    StateEvaluation<Kind, Context> enter(Context context)
    {
        require_task(context);
        if (!m_state->current(m_entered))
        {
            const auto exact = m_state->consecutive(m_entered);
            if (exact)
            {
                m_delta.template assign<Kind>(urd::resolve(m_entered_state, context.state().context()), context.state());
                m_delta.inputs = &context.inputs();
            }
            if (m_state->delta)
                m_entered_state.assign(context.state());
            m_state->enter(m_entered, exact);
        }
        return StateEvaluation<Kind, Context>(*this, std::move(context), m_entered.exact ? &m_delta : nullptr);
    }

private:
    /// Results of nodes evaluated in the current state, read through StateEvaluation, which demands them first.
    template<CategoryTag Category>
    [[nodiscard]] ygg::FreeRelationBuilderView result(EvaluationIndex<Category> index) const
    { return m_graph.result(index); }

    template<ConceptOrRoleTag Category>
    [[nodiscard]] size_t size(EvaluationIndex<Category> index) const
    { return m_graph.cardinality(index); }

    /// Changes of nodes updated from the transition into the current state.
    template<ConceptOrRoleTag Category>
    [[nodiscard]] const features::incremental::Delta<features::RelationTag>& delta(EvaluationIndex<Category> index) const
    {
        require_exact(static_cast<ygg::uint_t>(index.value));
        return m_graph.change(index);
    }

    /// Whether a node of the current state was updated from the transition, so that its delta is exact.
    [[nodiscard]] bool exact(ygg::uint_t index) const noexcept { return m_nodes[index].exact; }
};

template<tyr::TaskKind Kind, StateEvaluationContextConcept<Kind> Context>
class StateEvaluation
{
    IncrementalEvaluation<Kind>* m_evaluation;
    uint64_t m_epoch;
    Context m_context;
    const StateDelta* m_delta;  ///< The transition into the state, if known.

    friend class IncrementalEvaluation<Kind>;

    StateEvaluation(IncrementalEvaluation<Kind>& evaluation, Context context, const StateDelta* delta) :
        m_evaluation(&evaluation),
        m_epoch(evaluation.m_state->epoch),
        m_context(std::move(context)),
        m_delta(delta)
    {
    }

    IncrementalEvaluation<Kind>& current(ygg::uint_t index)
    {
        if (m_epoch != m_evaluation->m_state->epoch)
            throw std::logic_error("Incremental evaluation: this state evaluation is stale.");
        m_evaluation->demand(index, m_context, m_delta);
        return *m_evaluation;
    }

public:
    [[nodiscard]] const EvaluationGraph<Kind>& graph() const noexcept { return m_evaluation->graph(); }

    [[nodiscard]] const Context& context() const noexcept { return m_context; }

    /// The inputs as the feature hub binds them: those its graph reads are bound and converted when it is made.
    auto& inputs() noexcept { return m_context.inputs(); }

    template<CategoryTag Category>
    ygg::FreeRelationBuilderView evaluate(EvaluationIndex<Category> index)
    { return current(static_cast<ygg::uint_t>(index.value)).result(index); }

    template<ConceptOrRoleTag Category>
    size_t size(EvaluationIndex<Category> index)
    { return current(static_cast<ygg::uint_t>(index.value)).size(index); }

    template<ConceptOrRoleTag Category>
    const features::incremental::Delta<features::RelationTag>& delta(EvaluationIndex<Category> index)
    { return current(static_cast<ygg::uint_t>(index.value)).delta(index); }

    /// Whether a node, brought up to date, was updated from the transition into this state: its delta() exists only
    /// then.
    template<typename Index>
    bool exact(Index index)
    { return current(static_cast<ygg::uint_t>(index.value)).exact(static_cast<ygg::uint_t>(index.value)); }
};

}  // namespace runir::kr::description_logic::semantics::incremental

namespace runir::kr::description_logic::semantics
{

/// Evaluates in the graph: first demand in a state brings a node up to date; results already read in this state remain
/// stable as other roots are evaluated.
template<tyr::TaskKind Kind, runir::kr::description_logic::CategoryTag Category, StateEvaluationContextConcept<Kind> Context>
auto evaluate(runir::kr::description_logic::ConstructorView<Category> expression, incremental::StateEvaluation<Kind, Context>& context)
{ return context.evaluate(context.graph().index(expression)); }

}  // namespace runir::kr::description_logic::semantics

#endif
