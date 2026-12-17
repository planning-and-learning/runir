// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_POLICY_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_POLICY_HPP_

#include "runir/kr/description_logic/semantics/evaluation_context.hpp"
#include "runir/kr/description_logic/semantics/incremental/state_delta.hpp"
#include "runir/kr/description_logic/semantics/incremental/evaluation.hpp"
#include "runir/kr/features/semantics/evaluation_state.hpp"

#include <concepts>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <tyr/planning/states/state_repository.hpp>
#include <utility>

namespace runir::kr::description_logic::semantics
{

/// Preserve the ordinary memoized, interned evaluation contexts.
template<tyr::TaskKind Kind>
class FullEvaluationPolicy
{
public:
    FullEvaluationPolicy(const tyr::planning::Task<Kind>&,
                         std::span<const incremental::EvaluationRoot>,
                         const features::EvaluationState&,
                         const features::EvaluationState&) noexcept
    {
    }

    template<StateEvaluationContextConcept<Kind> Context>
    auto make_source_context(Context context)
    { return context; }

    template<StateEvaluationContextConcept<Kind> Context>
    auto make_target_context(Context context)
    { return context; }

};

/// Evaluates in the graph of a DeltaEvaluationPolicy: first demand in a state brings a node up to date; results
/// already read in this state remain stable as other roots are evaluated.
template<tyr::TaskKind Kind, runir::kr::description_logic::CategoryTag Category, StateEvaluationContextConcept<Kind> Context>
auto evaluate(runir::kr::description_logic::ConstructorView<Category> expression, incremental::StateEvaluation<Kind, Context>& context)
{ return context.evaluate(context.graph().index(expression)); }

/// Independent source and target evaluations retain their input snapshots and result buffers, each over the states of
/// its kind of context (a features::EvaluationState: advanced per state, invalidated per invocation). A state entered
/// right after the one entered before is reached by the delta between them (backward search moves included).
template<tyr::TaskKind Kind>
class DeltaEvaluationPolicy
{
    class Evaluation
    {
        incremental::IncrementalEvaluation<Kind> m_evaluation;
        /// A copy: the entered state may be a builder view of scratch storage. Its parts are its own (on the heap), not
        /// a repository's: the states entered may come from repositories this evaluation outlives.
        tyr::planning::StateBuilder<Kind> m_state = owned_state_builder();
        incremental::StateDelta m_delta;
        features::Stamp m_entered;  ///< The state m_state holds, and whether it was reached by m_delta.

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
        Evaluation(const tyr::planning::Task<Kind>& task, std::span<const incremental::EvaluationRoot> roots, const features::EvaluationState& kind) :
            m_evaluation(task, roots, kind)
        {
        }

        /// Enters the context's state: once per state of its kind, from the delta of the transition from the state
        /// entered right before (its atom changes, and its inputs, each of which knows its change or its value).
        template<StateEvaluationContextConcept<Kind> Context>
        incremental::StateEvaluation<Kind, Context> prepare(Context& context)
        {
            const auto& kind = m_evaluation.state();
            if (!kind.current(m_entered))
            {
                const auto exact = kind.consecutive(m_entered);
                if (exact)
                {
                    m_delta.template assign<Kind>(urd::resolve(m_state, context.state().context()), context.state());
                    m_delta.inputs = &context.inputs();
                }
                m_state.assign(context.state());
                kind.enter(m_entered, exact);
            }
            return m_evaluation.enter(context, m_entered.exact ? &m_delta : nullptr);
        }
    };

    Evaluation m_source;
    Evaluation m_target;

public:
    DeltaEvaluationPolicy(const tyr::planning::Task<Kind>& task,
                          std::span<const incremental::EvaluationRoot> roots,
                          const features::EvaluationState& source,
                          const features::EvaluationState& target) :
        m_source(task, roots, source),
        m_target(task, roots, target)
    {
    }

    DeltaEvaluationPolicy(const DeltaEvaluationPolicy&) = delete;
    DeltaEvaluationPolicy& operator=(const DeltaEvaluationPolicy&) = delete;
    DeltaEvaluationPolicy(DeltaEvaluationPolicy&&) = default;
    DeltaEvaluationPolicy& operator=(DeltaEvaluationPolicy&&) = default;
    ~DeltaEvaluationPolicy() = default;

    template<StateEvaluationContextConcept<Kind> Context>
    auto make_source_context(Context context)
    { return m_source.prepare(context); }

    template<StateEvaluationContextConcept<Kind> Context>
    auto make_target_context(Context context)
    { return m_target.prepare(context); }
};

/// Provide source and target feature contexts while retaining reusable evaluation storage, over the states of the
/// source and target kinds of context.
template<typename Policy, typename Kind>
concept EvaluationPolicyConcept =
    tyr::TaskKind<Kind>
    && std::constructible_from<Policy,
                               const tyr::planning::Task<Kind>&,
                               std::span<const incremental::EvaluationRoot>,
                               const features::EvaluationState&,
                               const features::EvaluationState&>
    && requires(Policy& policy, StateEvaluationContext<Kind> context) {
           { policy.make_source_context(context) } -> EvaluationContextConcept<Kind>;
           { policy.make_target_context(context) } -> EvaluationContextConcept<Kind>;
       };

}  // namespace runir::kr::description_logic::semantics

#endif
