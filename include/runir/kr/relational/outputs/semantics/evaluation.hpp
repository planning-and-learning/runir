// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_RELATIONAL_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/evaluation_state.hpp"
#include "runir/kr/relational/inputs/semantics/bind.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/relational/outputs/declarations.hpp"
#include "runir/kr/relational/outputs/syntax/feature_view.hpp"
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

namespace runir::kr::relational::outputs
{

/// A leaf of the features' queries (an atomic query or an input), maintained in one kind of context: its rows, and the
/// change into the current state where it was evaluated in the previous one.
struct Leaf
{
    runir::kr::relational::expression::QueryView<> query;
    runir::kr::relational::incremental::detail::QueryValue value;
    urd::handle<ygg::FreeScratchRelation> next;  ///< The rows read in the current state, before they replace `value`'s.
    runir::kr::features::Stamp stamp;            ///< Its delta is exact where the stamp's is.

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

/// A query's plan (its translation, compiled) and its evaluator, over its leaves.
struct Plan
{
    urd::Store<urd::sequence<Leaf*>> leaves;
    runir::kr::relational::incremental::QueryEvaluator evaluator;
    runir::kr::features::Stamp stamp;  ///< Its evaluator's delta is exact where the stamp's is.

    Plan(urd::Store<urd::sequence<Leaf*>> leaves_, runir::kr::relational::incremental::QueryEvaluator evaluator_) :
        leaves(std::move(leaves_)),
        evaluator(std::move(evaluator_))
    {
    }
};

/// The relational features of one kind of context, evaluated on demand once per state: each query's plan, each leaf
/// (shared by the plans) its rows, a numerical feature's value.
// ponytail: one plan per query, shared subqueries of different features are evaluated per plan; one plan over every root
// of a stratum shares them, at the cost of evaluating roots no feature reads in a state.
class ContextState : public runir::kr::features::ScalarState<ConcreteFeature, runir::kr::features::NumericalTag>
{
    std::unique_ptr<ygg::FreeScratchRelations> m_scratch = std::make_unique<ygg::FreeScratchRelations>();
    urd::Store<urd::map<runir::kr::relational::expression::QueryView<>, Leaf>, urd::stable_refs> m_leaves;
    urd::Store<urd::map<runir::kr::relational::expression::QueryView<>, Plan>, urd::stable_refs> m_plans;
    urd::Store<urd::sequence<ygg::FreeRelationBuilderView>> m_results;  ///< A plan's leaves' rows, as its evaluator reads them.
    urd::Store<urd::sequence<std::pair<ygg::FreeRelationBuilderView, ygg::FreeRelationBuilderView>>> m_changes;  ///< Their changes.

public:
    [[nodiscard]] ygg::FreeScratchRelations& scratch() noexcept { return *m_scratch; }

    /// The leaf of a query, made on its first use.
    Leaf& leaf(runir::kr::relational::expression::QueryView<> query) { return m_leaves.try_emplace(query, *m_scratch, query).first->second; }

    /// The plan of a query, made on its first use.
    Plan& plan(runir::kr::relational::expression::QueryView<> query)
    {
        if (const auto it = m_plans.find(query); it != m_plans.end())
            return it->second;
        auto translator = runir::kr::relational::expression::detail::QueryTranslator();
        const auto root = translator.translate(query);
        auto leaves = urd::Store<urd::sequence<Leaf*>> {};
        for (const auto leaf_query : translator.leaves())
            leaves.push_back(&leaf(leaf_query));
        return m_plans
            .try_emplace(query, std::move(leaves), runir::kr::relational::incremental::QueryEvaluator(*m_scratch, runir::kr::relational::compile_plan({ root })))
            .first->second;
    }

    /// Evaluates a plan into this state from its leaves, once they are: updated from their changes where every leaf's is
    /// exact and the plan was evaluated in the previous state, else initialized from their rows.
    void evaluate(Plan& plan)
    {
        if (current(plan.stamp))
            return;
        const auto updating = consecutive(plan.stamp) && std::ranges::all_of(plan.leaves, [](const Leaf* leaf) { return leaf->stamp.exact; });
        if (updating)
        {
            m_changes.clear();
            for (const auto* leaf : plan.leaves)
                m_changes.push_back(leaf->value.m_delta.change());
            plan.evaluator.update(m_changes);
        }
        else
        {
            m_results.clear();
            for (const auto* leaf : plan.leaves)
                m_results.push_back(leaf->value.result());
            plan.evaluator.initialize(m_results);
        }
        enter(plan.stamp, updating);
    }

    /// The plan of a query evaluated into this state.
    [[nodiscard]] const Plan& evaluated(runir::kr::relational::expression::QueryView<> query) const
    {
        const auto it = m_plans.find(query);
        if (it == m_plans.end() || !current(it->second.stamp))
            throw std::logic_error("Relational evaluation: a relational feature is read before it is evaluated into the state.");
        return it->second;
    }

    using ScalarState::enter;
    using EvaluationState::enter;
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

    /// The inputs bound in this state.
    [[nodiscard]] runir::kr::features::InputValues& inputs() const noexcept { return m_state->inputs(); }
    [[nodiscard]] const State& planning_state() const noexcept { return m_planning_state; }
    [[nodiscard]] runir::kr::description_logic::semantics::Builder& builder() const noexcept { return *m_builder; }
    [[nodiscard]] runir::kr::description_logic::semantics::DenotationRepository& repository() const noexcept { return *m_repository; }

    /// The number of objects of the state's task.
    [[nodiscard]] std::size_t objects() const { return static_cast<std::size_t>(m_planning_state.context().task()->task().num_objects()); }

    /// Evaluates a leaf that reads the state into it (an atomic query: the state's atoms, a goal's): a fluent or derived
    /// leaf with the atoms gained and lost where consecutive, a static one (the same in every state of the task) once.
    void enter_state(Leaf& leaf) const
    {
        const auto consecutive_leaf = m_state->consecutive(leaf.stamp);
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
                        m_state->enter(leaf.stamp, consecutive_leaf);
                    }
                    else
                    {
                        const auto filled = leaf.stamp.epoch != 0;
                        if (!filled)
                            leaf.initialize(fill);
                        m_state->enter(leaf.stamp, filled);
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
        m_state->enter(leaf.stamp, true);
    }

    /// Evaluates an input leaf into the state from its bound feature's value: a relation's tuples, a Boolean's empty row
    /// where it holds, a numerical's value; with the rows gained and lost where consecutive.
    template<runir::kr::features::FeatureTag Category>
    void enter_value(Leaf& leaf, const runir::kr::features::Value<Category>& value) const
    {
        const auto consecutive_leaf = m_state->consecutive(leaf.stamp);
        const auto fill = [&](ygg::FreeScratchRelation& rows)
        {
            if constexpr (std::same_as<Category, runir::kr::features::BooleanTag>)
            {
                if (runir::kr::features::value(value))
                    rows.insert(std::span<const ygg::Value> {});
            }
            else if constexpr (std::same_as<Category, runir::kr::features::NumericalTag>)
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
        m_state->enter(leaf.stamp, consecutive_leaf);
    }

    /// A leaf's rows in the state (for statistics): an input's from its bound feature's value, bound in this state.
    ygg::FreeRelationBuilderView leaf(runir::kr::relational::expression::QueryView<> query) const
    {
        auto& entry = state().leaf(query);
        enter_leaf<Kind>(entry, *this);
        return entry.value.result();
    }
};

/// Evaluates a leaf into the state, once: an input from its value bound in the state, its change taken where the bound
/// feature knows it; an atomic query from the state.
template<tyr::TaskKind Kind>
void enter_leaf(Leaf& leaf, const Context<Kind>& language_context)
{
    if (language_context.state().current(leaf.stamp))
        return;
    std::visit(
        [&]<typename Tag>(runir::kr::relational::expression::QueryView<Tag> query)
        {
            if constexpr (runir::kr::relational::expression::QueryInputTag<Tag>)
            {
                const auto input = query.input().identifier();
                const auto& values = language_context.inputs();
                if constexpr (std::same_as<runir::kr::relational::expression::InputCategory<Tag>, runir::kr::features::RelationTag>)
                {
                    if (language_context.state().consecutive(leaf.stamp))
                    {
                        if (const auto& known = values.change(input))
                        {
                            language_context.enter_change(leaf, *known);
                            return;
                        }
                    }
                }
                language_context.template enter_value<runir::kr::relational::expression::InputCategory<Tag>>(leaf, values.value(input));
            }
            else
                language_context.enter_state(leaf);
        },
        leaf.query.variant());
}

/// Evaluates a query into the state, once: its leaves (an input from its value bound there), then its plan.
template<tyr::TaskKind Kind>
const Plan& enter(runir::kr::relational::expression::QueryView<> query, const Context<Kind>& language_context)
{
    auto& plan = language_context.state().plan(query);
    if (!language_context.state().current(plan.stamp))
    {
        for (auto* leaf : plan.leaves)
            enter_leaf<Kind>(*leaf, language_context);
        language_context.state().evaluate(plan);
    }
    return plan;
}

/// A numerical relational feature evaluated into the state, once: its query's least value.
template<tyr::TaskKind Kind, typename C>
const runir::kr::features::ScalarSlot<runir::kr::features::NumericalTag>&
enter(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, C> feature, const Context<Kind>& language_context)
{
    return language_context.state().template enter<runir::kr::features::NumericalTag>(
        feature.index(),
        language_context.builder(),
        language_context.repository(),
        [&] { return runir::kr::relational::least_value(enter<Kind>(feature.query(), language_context).evaluator.result()); });
}

/// A relational feature's value: a relation's rows (built in place), a numerical's least value (interned).
template<tyr::TaskKind Kind, OutputCategory Category, typename C>
runir::kr::features::Value<Category> evaluate(urd::index_view<ConcreteFeature<Category>, C> feature, const Context<Kind>& context)
{
    if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
        return enter<Kind>(feature.query(), context).evaluator.result();
    else
        return runir::kr::features::value(enter<Kind>(feature, context), context.repository());
}

/// A relational feature's change from the previous state, where its plan was updated from its leaves' changes.
template<tyr::TaskKind Kind, OutputCategory Category, typename C>
std::optional<runir::kr::features::Change<Category>> change(urd::index_view<ConcreteFeature<Category>, C> feature, const Context<Kind>& context)
{
    if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
    {
        const auto& plan = enter<Kind>(feature.query(), context);
        if (!plan.stamp.exact)
            return std::nullopt;
        return &plan.evaluator.delta();
    }
    else
        return runir::kr::features::change(enter<Kind>(feature, context));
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

    template<OutputCategory Category, typename C>
    static Root root(urd::index_view<ConcreteFeature<Category>, C>)
    { return Root {}; }

private:
    runir::kr::TaskContext<Kind>* m_task;
    runir::kr::features::KindStates<ContextState> m_states;

    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    Context<Kind> make_context(const std::shared_ptr<ContextState>& kind, const S& state)
    { return Context<Kind>(kind, urd::unpacked(state), m_task->description_logic_builder, *m_task->description_logic_denotation_repository); }

public:
    Evaluation(runir::kr::TaskContext<Kind>& task_context, std::span<const Root>) :
        m_task(&task_context),
        m_states(std::same_as<Mode, runir::kr::features::DeltaEvaluationTag>)
    {
    }

    Evaluation(const Evaluation&) = delete;
    Evaluation& operator=(const Evaluation&) = delete;
    Evaluation(Evaluation&&) = delete;
    Evaluation& operator=(Evaluation&&) = delete;
    ~Evaluation() = default;

    /// Its contexts read no inputs when made: each binds an input as a feature reads it.
    template<typename Visit>
    void for_each_context_input(Visit&& /*visit*/) const noexcept
    {
    }

    void reset_source() noexcept { m_states.reset_source(); }
    void reset_target() noexcept { m_states.reset_target(); }
    void reset_call() noexcept { m_states.reset_call(); }

    /// Another invocation (module, arguments, caller): no value is kept from the previous state.
    void invalidate() noexcept { m_states.invalidate(); }

    void select(std::span<const Root>) noexcept { invalidate(); }

    /// Over a planning state alone (no module's arguments or registers).
    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    Context<Kind> make_source_context(runir::kr::TaskContext<Kind>&, const S& state)
    {
        invalidate();
        return make_context(m_states.source(), state);
    }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context<Kind> make_source_context(runir::kr::TaskContext<Kind>&, S state, const A&, const R&)
    { return make_context(m_states.source(), std::move(state)); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context<Kind> make_target_context(runir::kr::TaskContext<Kind>&, S state, const A&, const R&)
    { return make_context(m_states.target(), std::move(state)); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context<Kind> make_call_context(runir::kr::TaskContext<Kind>&, S state, const A&, const R&)
    { return make_context(m_states.call(), std::move(state)); }
};


/// Compiled once per task kind in src/kr/relational/outputs/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
extern template runir::kr::features::Value<runir::kr::features::NumericalTag> evaluate<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::NumericalTag>> change<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
extern template void enter_leaf<tyr::GroundTag>(Leaf&, const Context<tyr::GroundTag>&);
extern template class Context<tyr::GroundTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
extern template runir::kr::features::Value<runir::kr::features::NumericalTag> evaluate<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::NumericalTag>> change<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
extern template void enter_leaf<tyr::LiftedTag>(Leaf&, const Context<tyr::LiftedTag>&);
extern template class Context<tyr::LiftedTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::relational::outputs

#endif
