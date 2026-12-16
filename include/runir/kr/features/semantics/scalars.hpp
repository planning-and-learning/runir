// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_SCALARS_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_SCALARS_HPP_

#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/bound_values.hpp"
#include "runir/kr/task_context.hpp"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <tuple>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

/// What the languages of Boolean and numerical features share (measures, arithmetic, propositional): each feature's
/// value in a state, evaluated on demand once per state (an epoch), interned as a DL denotation.
namespace runir::kr::features
{

/// A Boolean or numerical feature's value in the current state, once it is evaluated there.
template<typename Category>
struct ScalarSlot
{
    std::uint64_t epoch = 0;  ///< The state it was evaluated in last (0: none).
    urd::index<runir::kr::description_logic::semantics::Denotation<Category>> value {};
    bool exact = false;    ///< Whether `changed` is known: it was evaluated in the previous state (Delta mode).
    bool changed = false;  ///< Whether its value differs from the previous state's.
};

/// The features of a language in one kind of context (a source's, a target's, a call's), by category and concrete
/// feature index.
template<typename... Categories>
class ScalarState
{
    std::tuple<urd::Store<urd::sequence<ScalarSlot<Categories>>>...> m_slots;

public:
    std::uint64_t epoch = 1;
    bool delta = false;  ///< Changes are kept from one state to the next.

    /// The slot of a concrete feature of Category, by its index (grown on demand).
    template<typename Category, typename Index>
    ScalarSlot<Category>& slot(Index feature)
    {
        auto& slots = std::get<urd::Store<urd::sequence<ScalarSlot<Category>>>>(m_slots);
        if (feature.value >= slots.size())
            slots.resize(feature.value + 1);
        return slots[feature.value];
    }

    /// Whether a concrete feature is evaluated into the current state.
    template<typename Category, typename Index>
    bool entered(Index feature)
    { return slot<Category>(feature).epoch == epoch; }

    /// Records a concrete feature's value in the current state, and whether it changed where it was evaluated in the
    /// previous one (Delta mode).
    template<typename Category, typename Index>
    void assign(Index feature, urd::index<runir::kr::description_logic::semantics::Denotation<Category>> value)
    {
        auto& entry = slot<Category>(feature);
        entry.exact = delta && entry.epoch + 1 == epoch;
        entry.changed = entry.exact && value != entry.value;
        entry.value = value;
        entry.epoch = epoch;
    }

    /// Another invocation: no value is kept from the previous state.
    void invalidate() noexcept { epoch += 2; }
};

/// The evaluation of a language's Boolean and numerical features over states: per kind of context one ScalarState,
/// read through Context (made from the state, the task context and the planning state).
template<tyr::TaskKind Kind, EvaluationModeTag Mode, typename Context>
class ScalarEvaluation
{
    using State = typename Context::State;

public:
    using TaskKind = Kind;

    /// A feature as a root: nothing to prepare.
    struct Root
    {
    };

    template<typename Concrete>
    static Root root(Concrete)
    { return Root {}; }

private:
    runir::kr::TaskContext<Kind>* m_task;
    std::shared_ptr<State> m_source = std::make_shared<State>();
    std::shared_ptr<State> m_target = std::make_shared<State>();
    std::shared_ptr<State> m_call = std::make_shared<State>();  ///< A call's arguments, evaluated from scratch.

public:
    ScalarEvaluation(runir::kr::TaskContext<Kind>& task_context, std::span<const Root>) : m_task(&task_context)
    { m_source->delta = m_target->delta = std::same_as<Mode, DeltaEvaluationTag>; }

    ScalarEvaluation(const ScalarEvaluation&) = delete;
    ScalarEvaluation& operator=(const ScalarEvaluation&) = delete;
    ScalarEvaluation(ScalarEvaluation&&) = delete;
    ScalarEvaluation& operator=(ScalarEvaluation&&) = delete;
    ~ScalarEvaluation() = default;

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
    Context make_source_context(runir::kr::TaskContext<Kind>&, const BoundValues&, const S& state)
    {
        invalidate();
        return Context(m_source, *m_task, state);
    }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context make_source_context(runir::kr::TaskContext<Kind>&, const BoundValues&, const S& state, const A&, const R&)
    { return Context(m_source, *m_task, state); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context make_target_context(runir::kr::TaskContext<Kind>&, const BoundValues&, const S& state, const A&, const R&)
    { return Context(m_target, *m_task, state); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context make_call_context(runir::kr::TaskContext<Kind>&, const BoundValues&, const S& state, const A&, const R&)
    {
        ++m_call->epoch;
        return Context(m_call, *m_task, state);
    }
};

}  // namespace runir::kr::features

#endif
