// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_ADAPTORS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_RELATIONAL_ADAPTORS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/bound_values.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/relational/adaptors/declarations.hpp"
#include "runir/kr/relational/adaptors/syntax/feature_view.hpp"
#include "runir/kr/relational/expression/optimization/translation.hpp"
#include "runir/kr/task_context.hpp"

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <runir/kr/relational/semantics/incremental/query.hpp>
#include <urd/elements/view.hpp>
#include <urd/repr/maps/unordered_flat_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <yggdrasil/formalism/free_relations.hpp>

namespace runir::kr::policy
{
class Repository;
}

namespace runir::kr::relational::adaptors
{

/// A leaf of the features' queries (an atomic query or an input), maintained in one kind of context: its rows, and the
/// change into the current state where it was evaluated in the previous one.
struct Leaf
{
    runir::kr::relational::expression::QueryView<> query;
    runir::kr::relational::incremental::detail::QueryValue value;
    urd::handle<ygg::FreeScratchRelation> next;  ///< The rows read in the current state, before they replace `value`'s.
    std::uint64_t epoch = 0;                     ///< The state it was evaluated in last (0: none).
    bool initialized = false;                    ///< It holds the rows of the state it was evaluated in last.
    bool exact = false;                          ///< Its delta is the exact change from the previous state.

    Leaf(ygg::FreeScratchRelations& scratch, runir::kr::relational::expression::QueryView<> query_) :
        query(query_),
        value(scratch, runir::kr::relational::expression::schema_of(query_)),
        next(scratch.draw(runir::kr::relational::expression::schema_of(query_)))
    {
    }

    /// Replaces its rows with those `fill(rows)` inserts, its delta the rows gained and lost.
    template<typename Fill>
    void assign(Fill&& fill)
    {
        value.m_delta.clear();
        next->clear();
        fill(*next);
        const auto now = next->view();
        const auto before = value.m_result->view();
        for (const auto row : now.rows())
            ygg::with_values(row,
                             [&](const auto& values)
                             {
                                 if (!before.contains(values))
                                     value.m_delta.added->insert(values);
                             });
        for (const auto row : before.rows())
            ygg::with_values(row,
                             [&](const auto& values)
                             {
                                 if (!now.contains(values))
                                     value.m_delta.removed->insert(values);
                             });
        std::swap(value.m_result, next);
    }

    /// Replaces its rows with those `fill(rows)` inserts, without a delta.
    template<typename Fill>
    void initialize(Fill&& fill)
    {
        value.m_delta.clear();
        value.m_result->clear();
        fill(*value.m_result);
    }
};

/// A query's plan (its translation, compiled) and its evaluator, over the leaves by input slot.
struct Plan
{
    urd::Store<urd::sequence<std::size_t>> leaves;
    runir::kr::relational::incremental::QueryEvaluator evaluator;
    std::uint64_t epoch = 0;   ///< The state it was evaluated in last (0: none).
    bool initialized = false;  ///< Its evaluator holds the result of the state it was evaluated in last.
    bool exact = false;        ///< Its delta is the exact change from the previous state.
};

/// A numerical relational feature's value in the current state (n_value), once it is evaluated there.
struct NumericalSlot
{
    std::uint64_t epoch = 0;
    urd::index<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::NumericalTag>> value {};
    bool exact = false;
    bool changed = false;
};

/// The relational features of one kind of context, evaluated on demand (bind_inputs) once per state; a state is an
/// epoch. Each query has its plan, each leaf (shared by the plans) its rows.
// ponytail: one plan per query, shared subqueries of different features are evaluated per plan; one plan over every root
// of a stratum shares them, at the cost of evaluating roots no feature reads in a state.
class ContextState
{
    std::unique_ptr<ygg::FreeScratchRelations> m_scratch = std::make_unique<ygg::FreeScratchRelations>();
    urd::Store<urd::sequence<std::unique_ptr<Leaf>>> m_leaves;
    urd::Store<urd::map<runir::kr::relational::expression::QueryView<>, std::size_t>> m_leaf_ids;
    urd::Store<urd::map<runir::kr::relational::expression::QueryView<>, std::unique_ptr<Plan>>> m_plans;
    urd::Store<urd::sequence<NumericalSlot>> m_numericals;
    urd::Store<urd::sequence<ygg::FreeRelationBuilderView>> m_results;  ///< A plan's leaves' rows, as its evaluator reads them.
    urd::Store<urd::sequence<std::pair<ygg::FreeRelationBuilderView, ygg::FreeRelationBuilderView>>> m_changes;  ///< Their changes.

public:
    std::uint64_t epoch = 1;
    bool delta = false;  ///< Plans are updated from their leaves' changes where they are exact.

    [[nodiscard]] ygg::FreeScratchRelations& scratch() noexcept { return *m_scratch; }

    std::size_t leaf_id(runir::kr::relational::expression::QueryView<> query)
    {
        if (const auto it = m_leaf_ids.find(query); it != m_leaf_ids.end())
            return it->second;
        m_leaves.push_back(std::make_unique<Leaf>(*m_scratch, query));
        m_leaf_ids.emplace(query, m_leaves.size() - 1);
        return m_leaves.size() - 1;
    }

    [[nodiscard]] Leaf& leaf(std::size_t id) noexcept { return *m_leaves[id]; }

    /// The plan of a query, made on its first use.
    Plan& plan(runir::kr::relational::expression::QueryView<> query)
    {
        if (const auto it = m_plans.find(query); it != m_plans.end())
            return *it->second;
        auto translator = runir::kr::relational::expression::detail::QueryTranslator();
        const auto root = translator.translate(query);
        auto leaves = urd::Store<urd::sequence<std::size_t>> {};
        for (const auto leaf : translator.leaves())
            leaves.push_back(leaf_id(leaf));
        auto plan = std::make_unique<Plan>(Plan { std::move(leaves),
                                                  runir::kr::relational::incremental::QueryEvaluator(*m_scratch, runir::kr::relational::compile_plan({ root })) });
        return *m_plans.emplace(query, std::move(plan)).first->second;
    }

    /// Evaluates a plan into this state from its leaves, once they are: updated from their changes where every leaf's is
    /// exact and the plan was evaluated in the previous state, else initialized from their rows.
    void evaluate(Plan& plan)
    {
        if (plan.epoch == epoch)
            return;
        const auto exact = std::ranges::all_of(plan.leaves, [&](std::size_t id) { return leaf(id).exact; });
        const auto updating = delta && plan.initialized && plan.epoch + 1 == epoch && exact;
        plan.epoch = 0;
        plan.initialized = false;
        if (updating)
        {
            m_changes.clear();
            for (const auto id : plan.leaves)
                m_changes.push_back(leaf(id).value.m_delta.change());
            plan.evaluator.update(m_changes);
        }
        else
        {
            m_results.clear();
            for (const auto id : plan.leaves)
                m_results.push_back(leaf(id).value.result());
            plan.evaluator.initialize(m_results);
        }
        plan.exact = updating;
        plan.initialized = true;
        plan.epoch = epoch;
    }

    /// The plan of a query evaluated into this state.
    [[nodiscard]] const Plan& evaluated(runir::kr::relational::expression::QueryView<> query) const
    {
        const auto it = m_plans.find(query);
        if (it == m_plans.end() || it->second->epoch != epoch)
            throw std::logic_error("Relational evaluation: a relational feature is read before it is evaluated into the state.");
        return *it->second;
    }

    NumericalSlot& numerical(urd::index<ConcreteFeature<runir::kr::description_logic::NumericalTag>> feature)
    {
        if (feature.value >= m_numericals.size())
            m_numericals.resize(feature.value + 1);
        return m_numericals[feature.value];
    }

    /// Another invocation: no plan or leaf is kept from the previous state.
    void invalidate() noexcept { epoch += 2; }
};

/// What relational features read in a state: the state, their plans and leaves, evaluated into it on demand, and where
/// a numerical value is interned.
template<tyr::TaskKind Kind>
class Context
{
public:
    /// The state, shared (as DL's context's: one type per task kind).
    using State = tyr::planning::SharedStateBuilderView<Kind>;

private:
    std::shared_ptr<ContextState> m_state;
    State m_planning_state;
    runir::kr::description_logic::semantics::Builder* m_builder;
    runir::kr::description_logic::semantics::DenotationRepository* m_repository;

    /// Inserts the atoms of an atomic query: the state's, or the goal's of a polarity.
    template<typename Tag, typename C>
    void read_atoms(urd::index_view<runir::kr::relational::expression::Query<Tag>, C> query, ygg::FreeScratchRelation& rows) const
    {
        const auto insert = [&](auto atom) { rows.insert(atom.row().values() | std::views::transform([](auto object) { return ygg::encode_value(object); })); };
        if constexpr (runir::kr::relational::expression::is_atomic_state_tag_v<Tag>)
        {
            for (const auto atom : m_planning_state.atoms(query.predicate()))
                insert(atom);
        }
        else if constexpr (runir::kr::relational::expression::is_atomic_goal_tag_v<Tag>)
        {
            for (const auto atom : m_planning_state.context().task()->task().goal().template atoms<typename Tag::FactKind>(query.polarity(), query.predicate()))
                insert(atom);
        }
        else
            throw std::logic_error("Relational evaluation: a query leaf is an atomic query or an input.");
    }

    /// Records a leaf evaluated into the state; its delta exact where `exact`.
    void finish(Leaf& leaf, bool exact) const
    {
        leaf.exact = exact;
        leaf.initialized = true;
        leaf.epoch = m_state->epoch;
    }

public:
    Context(std::shared_ptr<ContextState> state,
            State planning_state,
            runir::kr::description_logic::semantics::Builder& builder,
            runir::kr::description_logic::semantics::DenotationRepository& repository) :
        m_state(std::move(state)),
        m_planning_state(std::move(planning_state)),
        m_builder(&builder),
        m_repository(&repository)
    {
    }

    /// Over a state alone: its relational features are evaluated there only.
    Context(State planning_state,
            runir::kr::description_logic::semantics::Builder& builder,
            runir::kr::description_logic::semantics::DenotationRepository& repository) :
        Context(std::make_shared<ContextState>(), std::move(planning_state), builder, repository)
    {
    }

    [[nodiscard]] ContextState& state() const noexcept { return *m_state; }
    [[nodiscard]] const State& planning_state() const noexcept { return m_planning_state; }
    [[nodiscard]] runir::kr::description_logic::semantics::Builder& builder() const noexcept { return *m_builder; }
    [[nodiscard]] runir::kr::description_logic::semantics::DenotationRepository& repository() const noexcept { return *m_repository; }

    /// The number of objects of the state's task.
    [[nodiscard]] std::size_t objects() const { return static_cast<std::size_t>(m_planning_state.context().task()->task().num_objects()); }

    /// Whether a leaf, unless it is in the current state, was evaluated in the previous one, where its change can be
    /// kept (Delta mode).
    [[nodiscard]] bool consecutive(const Leaf& leaf) const noexcept
    { return m_state->delta && leaf.initialized && leaf.epoch + 1 == m_state->epoch; }

    /// Whether a leaf is evaluated in the current state.
    [[nodiscard]] bool entered(const Leaf& leaf) const noexcept { return leaf.epoch == m_state->epoch; }

    /// Evaluates a leaf that reads the state into it (an atomic query: the state's atoms, a goal's): a fluent or derived
    /// leaf with the atoms gained and lost where consecutive, a static one (the same in every state of the task) once.
    void enter_state(Leaf& leaf) const
    {
        const auto consecutive_leaf = consecutive(leaf);
        leaf.epoch = 0;
        std::visit(
            [&]<typename Tag>(runir::kr::relational::expression::QueryView<Tag> query)
            {
                if constexpr (runir::kr::relational::expression::QueryInputTag<Tag>)
                    throw std::logic_error("Relational evaluation: an input leaf is read from its bound feature, not the state.");
                else
                {
                    const auto fill = [&](ygg::FreeScratchRelation& rows) { read_atoms(query, rows); };
                    if constexpr (std::same_as<Tag, runir::kr::relational::expression::AtomicStateTag<tyr::formalism::FluentTag>>
                                  || std::same_as<Tag, runir::kr::relational::expression::AtomicStateTag<tyr::formalism::DerivedTag>>)
                    {
                        if (consecutive_leaf)
                            leaf.assign(fill);
                        else
                            leaf.initialize(fill);
                        finish(leaf, consecutive_leaf);
                    }
                    else
                    {
                        if (!leaf.initialized)
                            leaf.initialize(fill);
                        finish(leaf, leaf.initialized);
                    }
                }
            },
            leaf.query.variant());
    }

    /// Evaluates an input leaf into the state from its bound feature's change from the previous state (exact).
    void enter_change(Leaf& leaf, const runir::kr::features::Change<runir::kr::features::RelationTag>& change) const
    {
        leaf.value.m_delta.clear();
        runir::kr::features::for_each_tuple_change(change, [&](const auto& values, bool added) { leaf.value.set(values, added); });
        finish(leaf, true);
    }

    /// Evaluates an input leaf into the state from its bound feature's value: a relation's tuples, a Boolean's empty row
    /// where it holds, a numerical's value; with the rows gained and lost where consecutive.
    template<runir::kr::features::FeatureTag Category>
    void enter_value(Leaf& leaf, const runir::kr::features::Value<Category>& value) const
    {
        const auto consecutive_leaf = consecutive(leaf);
        const auto fill = [&](ygg::FreeScratchRelation& rows)
        {
            if constexpr (std::same_as<Category, runir::kr::description_logic::BooleanTag>)
            {
                if (runir::kr::features::value(value))
                    rows.insert(std::span<const ygg::Value> {});
            }
            else if constexpr (std::same_as<Category, runir::kr::description_logic::NumericalTag>)
            {
                const auto encoded = std::array { ygg::encode_value(runir::kr::features::value(value)) };
                rows.insert(std::span<const ygg::Value>(encoded));
            }
            else
                runir::kr::features::for_each_tuple(value,
                                                    [&](const auto& values)
                                                    {
                                                        rows.insert(values);
                                                        return true;
                                                    });
        };
        if (consecutive_leaf)
            leaf.assign(fill);
        else
            leaf.initialize(fill);
        finish(leaf, consecutive_leaf);
    }

    /// A leaf's rows in the state (for statistics): an input's from its bound feature's value (`values`).
    ygg::FreeRelationBuilderView leaf(runir::kr::relational::expression::QueryView<> query,
                                      const runir::kr::features::BoundValues& values,
                                      const runir::kr::features::Repository& repository) const
    {
        auto& entry = state().leaf(state().leaf_id(query));
        enter_leaf<Kind>(entry, repository, values, *this);
        return entry.value.result();
    }
};

/// Evaluates a leaf into the state, once: an input from its bound feature (`values`), its change taken where the
/// feature knows it; an atomic query from the state.
template<tyr::TaskKind Kind>
void enter_leaf(Leaf& leaf, const runir::kr::features::Repository& repository, const runir::kr::features::BoundValues& values, const Context<Kind>& language_context)
{
    if (language_context.entered(leaf))
        return;
    std::visit(
        [&]<typename Tag>(runir::kr::relational::expression::QueryView<Tag> query)
        {
            if constexpr (runir::kr::relational::expression::QueryInputTag<Tag>)
            {
                const auto feature = query.feature();
                if constexpr (std::same_as<runir::kr::relational::expression::InputCategory<Tag>, runir::kr::features::RelationTag>)
                {
                    if (language_context.consecutive(leaf))
                    {
                        if (const auto known = values.change(feature))
                        {
                            language_context.enter_change(leaf, *known);
                            return;
                        }
                    }
                }
                language_context.template enter_value<runir::kr::relational::expression::InputCategory<Tag>>(leaf, values.value(feature));
            }
            else
                language_context.enter_state(leaf);
        },
        leaf.query.variant());
}

/// Whether a relational feature is evaluated into the state: its plan, and a numerical feature's value.
template<tyr::TaskKind Kind, QueryCategory Category, typename C>
bool inputs_bound(urd::index_view<ConcreteFeature<Category>, C> feature, Context<Kind>& language_context)
{
    auto& state = language_context.state();
    if (state.plan(feature.query()).epoch != state.epoch)
        return false;
    if constexpr (std::same_as<Category, runir::kr::description_logic::NumericalTag>)
        return state.numerical(feature.index()).epoch == state.epoch;
    else
        return true;
}

/// Evaluates a relational feature into the state: its query's leaves (an input from its bound feature, `values`),
/// then its plan; a numerical feature's least value interned.
template<tyr::TaskKind Kind, QueryCategory Category, typename C>
void bind_inputs(urd::index_view<ConcreteFeature<Category>, C> feature, const runir::kr::features::BoundValues& values, Context<Kind>& language_context)
{
    auto& plan = language_context.state().plan(feature.query());
    if (plan.epoch != language_context.state().epoch)
    {
        for (const auto id : plan.leaves)
            enter_leaf<Kind>(language_context.state().leaf(id), feature.context(), values, language_context);
        language_context.state().evaluate(plan);
    }
    if constexpr (std::same_as<Category, runir::kr::description_logic::NumericalTag>)
    {
        auto& state = language_context.state();
        auto& slot = state.numerical(feature.index());
        if (slot.epoch == state.epoch)
            return;
        using Denotation = runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::NumericalTag>;
        auto& builder = language_context.builder();
        auto result = builder.template builder<Denotation>(runir::kr::relational::least_value(plan.evaluator.result()));
        const auto value = language_context.repository().insert(*result, builder.records()).first.index();
        slot.exact = state.delta && slot.epoch + 1 == state.epoch;
        slot.changed = slot.exact && value != slot.value;
        slot.value = value;
        slot.epoch = state.epoch;
    }
}

/// A relational feature's value: a relation's rows (built in place), a numerical's least value (interned).
template<tyr::TaskKind Kind, QueryCategory Category, typename C>
runir::kr::features::Value<Category> evaluate(urd::index_view<ConcreteFeature<Category>, C> feature, const Context<Kind>& context)
{
    if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
        return context.state().evaluated(feature.query()).evaluator.result();
    else
    {
        const auto& slot = context.state().numerical(feature.index());
        return context.repository().view(slot.value);
    }
}

/// A relational feature's change from the previous state, where its plan was updated from its leaves' changes.
template<tyr::TaskKind Kind, QueryCategory Category, typename C>
std::optional<runir::kr::features::Change<Category>> change(urd::index_view<ConcreteFeature<Category>, C> feature, const Context<Kind>& context)
{
    if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
    {
        const auto& plan = context.state().evaluated(feature.query());
        if (!plan.exact)
            return std::nullopt;
        return &plan.evaluator.delta();
    }
    else
    {
        const auto& slot = context.state().numerical(feature.index());
        if (!slot.exact)
            return std::nullopt;
        return slot.changed;
    }
}

/// The evaluation of relational features over states: per kind of context, each query's plan, evaluated when a feature
/// first reads it in a state.
template<typename Kind, typename Mode>
class Evaluation
{
    static_assert(tyr::TaskKind<Kind> && runir::kr::features::EvaluationModeTag<Mode>);

public:
    using TaskKind = Kind;

    /// A relational feature as a root: nothing to prepare (its plan is made when it is first read).
    struct Root
    {
    };

    template<QueryCategory Category, typename C>
    static Root root(urd::index_view<ConcreteFeature<Category>, C>)
    { return Root {}; }

private:
    runir::kr::TaskContext<Kind>* m_task;
    std::shared_ptr<ContextState> m_source = std::make_shared<ContextState>();
    std::shared_ptr<ContextState> m_target = std::make_shared<ContextState>();
    std::shared_ptr<ContextState> m_call = std::make_shared<ContextState>();  ///< A call's arguments, evaluated from scratch.

    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    Context<Kind> make_context(const std::shared_ptr<ContextState>& kind, const S& state)
    { return Context<Kind>(kind, urd::unpacked(state), m_task->description_logic_builder, *m_task->description_logic_denotation_repository); }

public:
    Evaluation(runir::kr::TaskContext<Kind>& task_context, std::span<const Root>) : m_task(&task_context)
    { m_source->delta = m_target->delta = std::same_as<Mode, runir::kr::features::DeltaEvaluationTag>; }

    Evaluation(const Evaluation&) = delete;
    Evaluation& operator=(const Evaluation&) = delete;
    Evaluation(Evaluation&&) = delete;
    Evaluation& operator=(Evaluation&&) = delete;
    ~Evaluation() = default;

    /// Its contexts read no features when made.
    template<typename Visit>
    void for_each_context_feature(Visit&& /*visit*/) const noexcept
    {
    }

    void reset_source() noexcept { ++m_source->epoch; }

    void reset_target() noexcept { ++m_target->epoch; }

    /// Another invocation (module, arguments, caller): no value is kept from the previous state.
    void invalidate() noexcept
    {
        m_source->invalidate();
        m_target->invalidate();
        m_call->invalidate();
    }

    void select(std::span<const Root>) noexcept { invalidate(); }

    /// Over a planning state alone (no module's arguments or registers).
    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    Context<Kind> make_source_context(runir::kr::TaskContext<Kind>&, const runir::kr::features::BoundValues&, const S& state)
    {
        invalidate();
        return make_context(m_source, state);
    }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context<Kind> make_source_context(runir::kr::TaskContext<Kind>&, const runir::kr::features::BoundValues&, S state, const A&, const R&)
    { return make_context(m_source, std::move(state)); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context<Kind> make_target_context(runir::kr::TaskContext<Kind>&, const runir::kr::features::BoundValues&, S state, const A&, const R&)
    { return make_context(m_target, std::move(state)); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context<Kind> make_call_context(runir::kr::TaskContext<Kind>&, const runir::kr::features::BoundValues&, S state, const A&, const R&)
    {
        ++m_call->epoch;
        return make_context(m_call, std::move(state));
    }
};


/// Compiled once per task kind in src/kr/relational/adaptors/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template bool inputs_bound<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, Context<tyr::GroundTag>&);
extern template void bind_inputs<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context<tyr::GroundTag>&);
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
extern template bool inputs_bound<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, Context<tyr::GroundTag>&);
extern template void bind_inputs<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context<tyr::GroundTag>&);
extern template runir::kr::features::Value<runir::kr::description_logic::NumericalTag> evaluate<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::NumericalTag>> change<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
extern template void enter_leaf<tyr::GroundTag>(Leaf&, const runir::kr::features::Repository&, const runir::kr::features::BoundValues&, const Context<tyr::GroundTag>&);
extern template class Context<tyr::GroundTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
extern template bool inputs_bound<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, Context<tyr::LiftedTag>&);
extern template void bind_inputs<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context<tyr::LiftedTag>&);
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
extern template bool inputs_bound<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, Context<tyr::LiftedTag>&);
extern template void bind_inputs<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context<tyr::LiftedTag>&);
extern template runir::kr::features::Value<runir::kr::description_logic::NumericalTag> evaluate<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::NumericalTag>> change<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
extern template void enter_leaf<tyr::LiftedTag>(Leaf&, const runir::kr::features::Repository&, const runir::kr::features::BoundValues&, const Context<tyr::LiftedTag>&);
extern template class Context<tyr::LiftedTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::relational::adaptors

#endif
