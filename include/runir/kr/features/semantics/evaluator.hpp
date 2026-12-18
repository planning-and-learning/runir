// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_EVALUATOR_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_EVALUATOR_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages_semantics.hpp"
#include "runir/kr/features/semantics/context.hpp"
#include "runir/kr/features/semantics/input_values.hpp"
#include "runir/kr/features/semantics/kept_contexts.hpp"
#include "runir/kr/features/semantics/value_builder.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <tuple>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/elements/view.hpp>

namespace runir::kr::features
{

/// Evaluates features of every language together (docs/evaluation/joint-evaluation.rst): one set of units per language,
/// over the contexts it makes. It belongs to one task and one thread; its contexts point into it.
template<tyr::TaskKind Kind, EvaluationModeTag Mode>
class Evaluator
{
    using UnitsTuple = boost::mp11::mp_apply<std::tuple, boost::mp11::mp_transform<std::shared_ptr, LanguageUnits>>;

    const ValueRepository* m_values;
    UnitsTuple m_units;
    InputValues m_inputs;
    KeptContexts<Kind> m_kept;
    std::uint64_t m_contexts = 0;  ///< The identifiers given (0: none).

    static constexpr bool delta = std::same_as<Mode, DeltaEvaluationTag>;

    Context<Kind> make(typename Context<Kind>::PlanningState state, std::optional<ValueRowRead> arguments, std::optional<ValueRowRead> registers)
    {
        auto identifier = m_kept.find(state, arguments, registers);
        if (identifier == 0)
            identifier = ++m_contexts;
        return Context<Kind>(identifier, delta, m_values, std::move(state), std::move(arguments), std::move(registers), &m_inputs, &m_kept, this);
    }

public:
    /// Over a task's states (its state repository) and values (its value repository).
    Evaluator(tyr::planning::StateRepository<Kind>& states, const ValueRepository& values) : m_values(&values), m_kept(states, values)
    {
        boost::mp11::mp_for_each<boost::mp11::mp_iota<boost::mp11::mp_size<LanguageUnits>>>(
            [&](auto position) { std::get<position>(m_units) = std::make_shared<boost::mp11::mp_at_c<LanguageUnits, position>>(); });
    }

    Evaluator(const Evaluator&) = delete;
    Evaluator& operator=(const Evaluator&) = delete;
    Evaluator(Evaluator&&) = delete;
    Evaluator& operator=(Evaluator&&) = delete;
    ~Evaluator() = default;

    /// A context over a planning state alone (an empty scope: a classifier's).
    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    Context<Kind> make_context(const S& state)
    { return make(urd::unpacked(state), std::nullopt, std::nullopt); }

    /// A context over a planning state and a module's arguments and registers, each as read (a view, or a builder's
    /// child).
    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context<Kind> make_context(const S& state, const A& arguments, const R& registers)
    {
        return make(urd::unpacked(state),
                    urd::visit_view(arguments, [](const auto& form) -> ValueRowRead { return form; }),
                    urd::visit_view(registers, [](const auto& form) -> ValueRowRead { return form; }));
    }

    /// The units of the language at `Position` in FeatureLanguages.
    template<std::size_t Position>
    [[nodiscard]] const std::shared_ptr<boost::mp11::mp_at_c<LanguageUnits, Position>>& units() const noexcept
    { return std::get<Position>(m_units); }
};

}  // namespace runir::kr::features

#endif
