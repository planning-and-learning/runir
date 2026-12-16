// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_SCALARS_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_SCALARS_HPP_

#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/evaluation_state.hpp"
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

/// What the languages of Boolean and numerical features share (measures, arithmetic, propositional): their contexts and
/// their evaluation over the three kinds of context (evaluation_state.hpp: each feature's value in a state, evaluated
/// on demand once per state, interned as a DL denotation).
namespace runir::kr::features
{

/// What a language of Boolean and numerical features without state atoms (measures, arithmetic) reads in a state: its
/// kind's state (State, a ScalarState), and where a value is interned.
template<typename S>
class ScalarContext
{
    std::shared_ptr<S> m_state;
    runir::kr::description_logic::semantics::Builder* m_builder;
    runir::kr::description_logic::semantics::DenotationRepository* m_repository;

public:
    using State = S;

    ScalarContext(std::shared_ptr<State> state,
                  runir::kr::description_logic::semantics::Builder& builder,
                  runir::kr::description_logic::semantics::DenotationRepository& repository) :
        m_state(std::move(state)),
        m_builder(&builder),
        m_repository(&repository)
    {
    }

    /// Over a state alone: its features are evaluated there only.
    ScalarContext(runir::kr::description_logic::semantics::Builder& builder, runir::kr::description_logic::semantics::DenotationRepository& repository) :
        ScalarContext(std::make_shared<State>(), builder, repository)
    {
    }

    /// One kind of context of an evaluation (ScalarEvaluation).
    template<tyr::TaskKind Kind, typename PlanningState>
    ScalarContext(std::shared_ptr<State> state, runir::kr::TaskContext<Kind>& task_context, const PlanningState& /*planning_state*/) :
        ScalarContext(std::move(state), task_context.description_logic_builder, *task_context.description_logic_denotation_repository)
    {
    }

    [[nodiscard]] State& state() const noexcept { return *m_state; }
    [[nodiscard]] InputValues& inputs() const noexcept { return m_state->inputs(); }
    [[nodiscard]] runir::kr::description_logic::semantics::Builder& builder() const noexcept { return *m_builder; }
    [[nodiscard]] runir::kr::description_logic::semantics::DenotationRepository& repository() const noexcept { return *m_repository; }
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
    KindStates<State> m_states;

public:
    ScalarEvaluation(runir::kr::TaskContext<Kind>& task_context, std::span<const Root>) :
        m_task(&task_context),
        m_states(std::same_as<Mode, DeltaEvaluationTag>)
    {
    }

    ScalarEvaluation(const ScalarEvaluation&) = delete;
    ScalarEvaluation& operator=(const ScalarEvaluation&) = delete;
    ScalarEvaluation(ScalarEvaluation&&) = delete;
    ScalarEvaluation& operator=(ScalarEvaluation&&) = delete;
    ~ScalarEvaluation() = default;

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
    Context make_source_context(runir::kr::TaskContext<Kind>&, const S& state)
    {
        invalidate();
        return Context(m_states.source(), *m_task, state);
    }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context make_source_context(runir::kr::TaskContext<Kind>&, const S& state, const A&, const R&)
    { return Context(m_states.source(), *m_task, state); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context make_target_context(runir::kr::TaskContext<Kind>&, const S& state, const A&, const R&)
    { return Context(m_states.target(), *m_task, state); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context make_call_context(runir::kr::TaskContext<Kind>&, const S& state, const A&, const R&)
    { return Context(m_states.call(), *m_task, state); }
};

}  // namespace runir::kr::features

#endif
