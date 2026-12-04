// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_EVALUATION_POLICY_HPP_
#define RUNIR_KR_DL_SEMANTICS_EVALUATION_POLICY_HPP_

#include "runir/kr/dl/semantics/evaluation_context.hpp"
#include "runir/kr/dl/semantics/incremental/delta.hpp"
#include "runir/kr/dl/semantics/incremental/evaluation.hpp"
#include "runir/kr/dl/semantics/register_values_builder.hpp"

#include <concepts>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <tyr/planning/states/state_repository.hpp>
#include <utility>

namespace runir::kr::dl::semantics
{

namespace detail
{
/// Defined in the library, so that the policy does not need the definition of EvaluationWorkspace.
runir::kr::database::Workspace& get_database_workspace(EvaluationWorkspace& workspace) noexcept;
}

/// Preserve the ordinary memoized, interned evaluation contexts.
template<tyr::TaskKind Kind>
class FullEvaluationPolicy
{
public:
    FullEvaluationPolicy(const tyr::planning::Task<Kind>&, std::span<const incremental::EvaluationRoot>) noexcept {}

    void reset_source() noexcept {}

    void reset_target() noexcept {}

    void invalidate() noexcept {}

    template<StateEvaluationContextConcept<Kind> Context>
    auto make_source_context(Context context)
    { return context; }

    template<StateEvaluationContextConcept<Kind> Context>
    auto make_target_context(Context context)
    { return context; }
};

/// Evaluates in the graph of a DeltaEvaluationPolicy: first demand in a state brings a node up to date; results
/// already read in this state remain stable as other roots are evaluated.
template<tyr::TaskKind Kind, runir::kr::dl::CategoryTag Category, StateEvaluationContextConcept<Kind> Context>
auto evaluate(runir::kr::dl::ConstructorView<Category> expression, incremental::StateEvaluation<Kind, Context>& context)
{ return context.evaluate(context.graph().get_index(expression)); }

template<tyr::TaskKind Kind, StateEvaluationContextConcept<Kind> Context>
auto evaluate(runir::kr::dl::QueryView<> expression, incremental::StateEvaluation<Kind, Context>& context)
{ return urd::resolve(context.evaluate(context.graph().get_index(expression)), *context.context().get_state().context().task()->repository()); }

/// Independent source and target evaluations retain their input snapshots and result buffers.
/// Differences are computed between evaluations, including backward search moves;
/// invocation changes explicitly invalidate dynamic baselines.
template<tyr::TaskKind Kind>
class DeltaEvaluationPolicy
{
    class Evaluation
    {
        const tyr::planning::Task<Kind>* m_task;
        incremental::IncrementalEvaluation<Kind> m_evaluation;
        /// A copy: the entered state may be a builder view of scratch storage. Its parts are its own (on the heap), not
        /// a repository's: the states entered may come from repositories this evaluation outlives.
        tyr::planning::StateBuilder<Kind> m_state = owned_state_builder();
        urd::builder<RegisterValues, runir::kr::dl::semantics::DenotationRepository> m_registers;
        incremental::Delta m_delta;
        bool m_has_previous = false;  ///< m_state holds the previously entered state.
        bool m_entered = false;       ///< The current state is entered.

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

    public:
        Evaluation(const tyr::planning::Task<Kind>& task, std::span<const incremental::EvaluationRoot> roots) : m_task(&task), m_evaluation(task, roots) {}

        void reset() noexcept { m_entered = false; }

        void invalidate() noexcept { m_has_previous = m_entered = false; }

        template<StateEvaluationContextConcept<Kind> Context>
        incremental::StateEvaluation<Kind, Context> prepare(Context& context)
        {
            const auto& task = *m_task;
            if (&*context.get_state().context().task() != &task)
                throw std::invalid_argument("Delta evaluation requires states from its planning task.");
            if (m_entered)
                return m_evaluation.resume(context, m_delta, detail::get_database_workspace(context.get_workspace()));
            auto evaluation = [&]
            {
                if (!std::exchange(m_has_previous, false))
                    return m_evaluation.enter(context);
                urd::visit_view(context.registers(),
                                [&](const auto& registers)
                                {
                                    m_delta.template assign<Kind>(urd::resolve(m_state, context.get_state().context()),
                                                                  urd::resolve(m_registers, context.get_denotation_repository()),
                                                                  context.get_state(),
                                                                  registers);
                                });
                return m_evaluation.enter(context, m_delta, detail::get_database_workspace(context.get_workspace()));
            }();
            m_state.assign(context.get_state());
            urd::visit_view(context.registers(), [this](const auto& registers) { assign(m_registers, registers); });
            m_has_previous = m_entered = true;
            return evaluation;
        }
    };

    Evaluation m_source;
    Evaluation m_target;

public:
    DeltaEvaluationPolicy(const tyr::planning::Task<Kind>& task, std::span<const incremental::EvaluationRoot> roots) :
        m_source(task, roots),
        m_target(task, roots)
    {
    }

    DeltaEvaluationPolicy(const DeltaEvaluationPolicy&) = delete;
    DeltaEvaluationPolicy& operator=(const DeltaEvaluationPolicy&) = delete;
    DeltaEvaluationPolicy(DeltaEvaluationPolicy&&) = default;
    DeltaEvaluationPolicy& operator=(DeltaEvaluationPolicy&&) = default;
    ~DeltaEvaluationPolicy() = default;

    void reset_source() noexcept { m_source.reset(); }

    void reset_target() noexcept { m_target.reset(); }

    void invalidate() noexcept
    {
        m_source.invalidate();
        m_target.invalidate();
    }

    template<StateEvaluationContextConcept<Kind> Context>
    auto make_source_context(Context context)
    { return m_source.prepare(context); }

    template<StateEvaluationContextConcept<Kind> Context>
    auto make_target_context(Context context)
    { return m_target.prepare(context); }
};

/// Provide source and target feature contexts while retaining reusable evaluation storage.
template<typename Policy, typename Kind>
concept EvaluationPolicyConcept =
    tyr::TaskKind<Kind> && std::constructible_from<Policy, const tyr::planning::Task<Kind>&, std::span<const incremental::EvaluationRoot>>
    && requires(Policy& policy, StateEvaluationContext<Kind> context) {
           { policy.reset_source() } noexcept -> std::same_as<void>;
           { policy.reset_target() } noexcept -> std::same_as<void>;
           { policy.invalidate() } noexcept -> std::same_as<void>;
           { policy.make_source_context(context) } -> EvaluationContextConcept<Kind>;
           { policy.make_target_context(context) } -> EvaluationContextConcept<Kind>;
       };

template<tyr::TaskKind Kind>
#if RUNIR_DELTA_EVALUATION
using DefaultEvaluationPolicy = DeltaEvaluationPolicy<Kind>;
#else
using DefaultEvaluationPolicy = FullEvaluationPolicy<Kind>;
#endif

}  // namespace runir::kr::dl::semantics

#endif
