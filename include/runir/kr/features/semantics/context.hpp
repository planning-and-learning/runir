// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_CONTEXT_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_CONTEXT_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/input_values.hpp"
#include "runir/kr/features/semantics/kept_contexts.hpp"
#include "runir/kr/features/semantics/value_builder.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <utility>
#include <variant>

namespace runir::kr::features
{

template<tyr::TaskKind Kind, EvaluationModeTag Mode>
class Evaluator;

/// What every language reads while it evaluates a unit (docs/evaluation/full-and-delta.rst): a planning state, a scope
/// (a module's arguments and registers), the inputs the hub bound in it, and whether changes are kept (Delta mode). An
/// evaluator makes it (Evaluator::make_context); its identifier tells the evaluator's contexts apart.
template<tyr::TaskKind Kind>
class Context
{
public:
    using PlanningState = tyr::planning::SharedStateBuilderView<Kind>;
    using EvaluatorPointer = std::variant<Evaluator<Kind, FullEvaluationTag>*, Evaluator<Kind, DeltaEvaluationTag>*>;

private:
    std::uint64_t m_identifier;
    bool m_delta;
    const ValueRepository* m_values;
    PlanningState m_state;
    std::optional<ValueRowRead> m_arguments;
    std::optional<ValueRowRead> m_registers;
    InputValues* m_inputs;
    KeptContexts<Kind>* m_contexts;
    EvaluatorPointer m_evaluator;

public:
    Context(std::uint64_t identifier,
            bool delta,
            const ValueRepository* values,
            PlanningState state,
            std::optional<ValueRowRead> arguments,
            std::optional<ValueRowRead> registers,
            InputValues* inputs,
            KeptContexts<Kind>* contexts,
            EvaluatorPointer evaluator) :
        m_identifier(identifier),
        m_delta(delta),
        m_values(values),
        m_state(std::move(state)),
        m_arguments(std::move(arguments)),
        m_registers(std::move(registers)),
        m_inputs(inputs),
        m_contexts(contexts),
        m_evaluator(evaluator)
    {
    }

    [[nodiscard]] std::uint64_t identifier() const noexcept { return m_identifier; }

    /// The context its evaluator read in before this one (0: none): a unit last evaluated there may be updated.
    [[nodiscard]] std::uint64_t previous() const noexcept { return m_contexts->previous(); }

    /// Whether changes are kept from one context to the next.
    [[nodiscard]] bool delta() const noexcept { return m_delta; }

    /// The inputs the hub bound in this context.
    [[nodiscard]] InputValues& inputs() const noexcept { return *m_inputs; }

    /// The task's values: the relations a scope row names (call arguments).
    [[nodiscard]] const ValueRepository& values() const noexcept { return *m_values; }

    [[nodiscard]] const PlanningState& state() const noexcept { return m_state; }

    /// The atoms added and removed since the previous context (Delta mode).
    [[nodiscard]] const tyr::planning::AtomDelta& changes() const { return m_contexts->changes(m_state); }

    [[nodiscard]] const ValueRowRead& arguments() const
    {
        if (!m_arguments)
            throw std::logic_error("Context: an argument is read outside a module.");
        return *m_arguments;
    }

    [[nodiscard]] const ValueRowRead& registers() const
    {
        if (!m_registers)
            throw std::logic_error("Context: a register is read outside a module.");
        return *m_registers;
    }

    [[nodiscard]] const EvaluatorPointer& evaluator() const noexcept { return m_evaluator; }

    /// Makes this the context its evaluator reads in; the inputs bound in another are dropped.
    void enter() const
    {
        if (m_contexts->enter(m_identifier, m_state, m_arguments, m_registers))
            m_inputs->clear();
    }
};

}  // namespace runir::kr::features

#endif
