// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_STATE_EVALUATION_CONTEXT_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_STATE_EVALUATION_CONTEXT_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/evaluation_storage.hpp"
#include "runir/kr/features/semantics/input_values.hpp"

#include <array>
#include <concepts>
#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <utility>
#include <variant>

namespace runir::kr::description_logic::semantics
{

/// Evaluation reads state contents; it does not require registered state identity.
template<typename Context, typename Kind>
concept StateEvaluationResourcesConcept = tyr::TaskKind<Kind> && requires(Context& context, const Context& const_context) {
    { const_context.state() } -> tyr::planning::StateBuilderViewConcept<Kind>;
    { context.caches() } -> std::same_as<DenotationCaches&>;
    { context.inputs() } -> std::same_as<runir::kr::features::InputValues&>;
};

/// Recursive contexts retain their family, task kind, resources, and navigation.
template<typename Context, typename Kind>
concept StateEvaluationNavigationConcept = StateEvaluationResourcesConcept<Context, Kind> && requires(const Context& context) {
    { context.child_context() } -> std::same_as<Context>;
};

template<typename Context, typename Kind>
concept StateEvaluationContextConcept =
    StateEvaluationResourcesConcept<std::remove_reference_t<Context>, Kind> && requires(const std::remove_reference_t<Context>& context) {
        { context.child_context() } -> StateEvaluationNavigationConcept<Kind>;
    };

/// Every context carries its inputs as the feature hub binds them: an input evaluates to its bound feature's value.
/// Its state is a shared view (urd::unpacked: a borrowed state unowned), one type per task kind: the names of everything
/// over the context spell it, not the state's view type, and nothing is instantiated per kind of state view.
template<tyr::TaskKind Kind>
class StateEvaluationContext
{
public:
    using State = tyr::planning::SharedStateBuilderView<Kind>;

private:
    State m_state;
    DenotationCaches* m_caches;
    EvaluationStorage* m_intermediates;
    runir::kr::features::InputValues* m_inputs;

public:
    using KindType = Kind;

    /// Over a state and its inputs.
    StateEvaluationContext(State state, EvaluationStorage& storage, runir::kr::features::InputValues& inputs) :
        m_state(std::move(state)),
        m_caches(&storage.caches()),
        m_intermediates(&storage),
        m_inputs(&inputs)
    {
    }

    /// Over a state alone: the storage's inputs, bound as features read them.
    StateEvaluationContext(const State& state, EvaluationStorage& storage) : StateEvaluationContext(state, storage, storage.inputs()) {}

    /// Roots cached in `caches`, their children in the storage's.
    StateEvaluationContext(State state, DenotationCaches& caches, EvaluationStorage& intermediates, runir::kr::features::InputValues& inputs) :
        StateEvaluationContext(std::move(state), intermediates, inputs)
    { m_caches = &caches; }

    [[nodiscard]] const State& state() const noexcept { return m_state; }

    DenotationCaches& caches() noexcept { return *m_caches; }

    /// The inputs as the feature hub binds them.
    runir::kr::features::InputValues& inputs() noexcept { return *m_inputs; }

    /// Children use the storage's caches.
    [[nodiscard]] StateEvaluationContext child_context() const noexcept
    {
        auto result = *this;
        result.m_caches = &m_intermediates->caches();
        return result;
    }
};

}

#endif
