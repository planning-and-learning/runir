// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_STATE_EVALUATION_CONTEXT_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_STATE_EVALUATION_CONTEXT_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/evaluation_storage.hpp"
#include "runir/kr/description_logic/semantics/input_values.hpp"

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

namespace detail
{

/// Defined in the library, so that the contexts need only declarations of their resources.
EvaluationWorkspace& workspace(Builder& builder) noexcept;
const tyr::formalism::Repository* get_formalism_repository(const DenotationRepository& repository) noexcept;

}  // namespace detail

/// Evaluation reads state contents; it does not require registered state identity.
template<typename Context, typename Kind>
concept StateEvaluationResourcesConcept = tyr::TaskKind<Kind> && requires(Context& context, const Context& const_context) {
    { const_context.state() } -> tyr::planning::StateBuilderViewConcept<Kind>;
    { context.builder() } -> std::same_as<Builder&>;
    { context.denotation_repository() } -> std::same_as<DenotationRepository&>;
    { context.workspace() } -> std::same_as<EvaluationWorkspace&>;
    { context.caches() } -> std::same_as<DenotationCaches&>;
    { const_context.inputs() } -> std::same_as<const InputValues&>;
};

/// Recursive contexts retain their family, task kind, resources, and navigation.
template<typename Context, typename Kind>
concept StateEvaluationNavigationConcept = StateEvaluationResourcesConcept<Context, Kind> && requires(const Context& context) {
    { context.for_result(false) } -> std::same_as<Context>;
    { context.child_context() } -> std::same_as<Context>;
};

template<typename Context, typename Kind>
concept StateEvaluationContextConcept =
    StateEvaluationResourcesConcept<std::remove_reference_t<Context>, Kind> && requires(const std::remove_reference_t<Context>& context) {
        { context.for_result(false) } -> StateEvaluationNavigationConcept<Kind>;
        { context.child_context() } -> StateEvaluationNavigationConcept<Kind>;
    };

/// Every context carries the values of its inputs: none unless the feature hub binds them; evaluating an input that
/// the context does not bind throws.
/// Its state is a shared view (urd::unpacked: a borrowed state unowned), one type per task kind: the names of everything
/// over the context spell it, not the state's view type, and nothing is instantiated per kind of state view.
template<tyr::TaskKind Kind>
class StateEvaluationContext
{
public:
    using State = tyr::planning::SharedStateBuilderView<Kind>;

private:
    State m_state;
    Builder* m_builder;
    DenotationCaches* m_caches;
    std::array<DenotationRepository*, 2> m_denotations;
    EvaluationStorage* m_intermediates;
    InputValues* m_inputs;
    bool m_result_is_static = false;

    void select_result(bool is_static) noexcept { m_result_is_static = is_static; }

    void select_children() noexcept
    {
        m_caches = &m_intermediates->caches();
        m_denotations = { &m_intermediates->denotation_repository(false), &m_intermediates->denotation_repository(true) };
    }

    /// Retains computed roots in an existing repository while children use reusable storage.
    void select_roots(DenotationCaches& caches, DenotationRepository& repository)
    {
        if (detail::get_formalism_repository(repository) != m_state.context().task()->repository().get())
            throw std::invalid_argument("Evaluation requires a result repository for the same planning task.");
        m_caches = &caches;
        m_denotations = { &repository, &repository };
    }

public:
    using KindType = Kind;

    /// Over a state and the values of its inputs.
    StateEvaluationContext(State state, Builder& builder, EvaluationStorage& storage, InputValues& inputs) :
        m_state(std::move(state)),
        m_builder(&builder),
        m_caches(&storage.caches()),
        m_denotations { &storage.denotation_repository(false), &storage.denotation_repository(true) },
        m_intermediates(&storage),
        m_inputs(&inputs)
    {
        if (storage.denotation_repository(false).template pointer<tyr::formalism::Repository>() != m_state.context().task()->repository())
            throw std::invalid_argument("Evaluation requires a result repository for the same planning task.");
    }

    /// Over a state alone: the storage's inputs, bound as features read them.
    StateEvaluationContext(const State& state, Builder& builder, EvaluationStorage& storage) :
        StateEvaluationContext(state, builder, storage, storage.inputs())
    {
    }

    /// Retain computed roots in an existing repository while children use reusable storage.
    StateEvaluationContext(State state,
                           Builder& builder,
                           DenotationCaches& caches,
                           DenotationRepository& repository,
                           EvaluationStorage& intermediates,
                           InputValues& inputs) :
        StateEvaluationContext(std::move(state), builder, intermediates, inputs)
    { select_roots(caches, repository); }

    StateEvaluationContext(const State& state, Builder& builder, DenotationCaches& caches, DenotationRepository& repository, EvaluationStorage& intermediates) :
        StateEvaluationContext(state, builder, caches, repository, intermediates, intermediates.inputs())
    {
    }

    [[nodiscard]] const State& state() const noexcept { return m_state; }

    Builder& builder() noexcept { return *m_builder; }

    [[nodiscard]] DenotationRepository& denotation_repository(bool is_static) const noexcept { return *m_denotations[is_static]; }

    [[nodiscard]] DenotationRepository& denotation_repository() const noexcept { return denotation_repository(m_result_is_static); }

    EvaluationWorkspace& workspace() noexcept { return detail::workspace(*m_builder); }

    DenotationCaches& caches() noexcept { return *m_caches; }

    [[nodiscard]] const InputValues& inputs() const noexcept { return *m_inputs; }

    InputValues& inputs() noexcept { return *m_inputs; }

    /// Copies only borrowed views and references; result payloads stay put.
    [[nodiscard]] StateEvaluationContext for_result(bool is_static) const noexcept
    {
        auto result = *this;
        result.select_result(is_static);
        return result;
    }

    /// Recursive results use the reusable intermediate caches and repositories.
    [[nodiscard]] StateEvaluationContext child_context() const noexcept
    {
        auto result = *this;
        result.select_children();
        return result;
    }
};

/// The value of an input, which only the feature hub binds.
template<CategoryTag Category, typename Context>
DenotationView<Category> input_value(const Context& context, InputIdentifier<Category> identifier)
{ return context.inputs().at(identifier); }

}

#endif
