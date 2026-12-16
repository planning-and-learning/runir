// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_POLICY_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_POLICY_HPP_

#include "runir/kr/description_logic/semantics/evaluation_context.hpp"
#include "runir/kr/description_logic/semantics/incremental/delta.hpp"
#include "runir/kr/description_logic/semantics/incremental/evaluation.hpp"
#include "runir/kr/description_logic/semantics/input_values.hpp"

#include <concepts>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <tyr/planning/states/state_repository.hpp>
#include <utility>

namespace runir::kr::description_logic::semantics
{

namespace detail
{
/// Defined in the library, so that the policy does not need the definition of EvaluationWorkspace.
runir::kr::relational::Workspace& database_workspace(EvaluationWorkspace& workspace) noexcept;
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

    /// Full evaluation reads no changes.
    template<StateEvaluationContextConcept<Kind> Context, typename InputChanges>
    auto make_source_context(Context context, const InputChanges&)
    { return context; }

    template<StateEvaluationContextConcept<Kind> Context, typename InputChanges>
    auto make_target_context(Context context, const InputChanges&)
    { return context; }
};

/// Evaluates in the graph of a DeltaEvaluationPolicy: first demand in a state brings a node up to date; results
/// already read in this state remain stable as other roots are evaluated.
template<tyr::TaskKind Kind, runir::kr::description_logic::CategoryTag Category, StateEvaluationContextConcept<Kind> Context>
auto evaluate(runir::kr::description_logic::ConstructorView<Category> expression, incremental::StateEvaluation<Kind, Context>& context)
{ return context.evaluate(context.graph().index(expression)); }

/// Independent source and target evaluations retain their input snapshots and result buffers.
/// Differences are computed between evaluations, including backward search moves;
/// invocation changes explicitly invalidate dynamic baselines.
template<tyr::TaskKind Kind>
class DeltaEvaluationPolicy
{
    class Evaluation
    {
        incremental::IncrementalEvaluation<Kind> m_evaluation;
        /// A copy: the entered state may be a builder view of scratch storage. Its parts are its own (on the heap), not
        /// a repository's: the states entered may come from repositories this evaluation outlives.
        tyr::planning::StateBuilder<Kind> m_state = owned_state_builder();
        InputValues m_inputs;  ///< the previously entered state's input values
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
        Evaluation(const tyr::planning::Task<Kind>& task, std::span<const incremental::EvaluationRoot> roots) : m_evaluation(task, roots) {}

        void reset() noexcept { m_entered = false; }

        void invalidate() noexcept { m_has_previous = m_entered = false; }

        /// Enters the context's state: from the delta of the transition from the state entered before, which
        /// `assign_delta(delta, previous_inputs, previous_state)` fills (false where it knows no exact input change: the
        /// state is then entered afresh).
        template<StateEvaluationContextConcept<Kind> Context, typename AssignDelta>
        incremental::StateEvaluation<Kind, Context> prepare(Context& context, const AssignDelta& assign_delta)
        {
            if (m_entered)
                return m_evaluation.resume(context, m_delta, detail::database_workspace(context.workspace()));
            auto evaluation = [&]
            {
                if (!std::exchange(m_has_previous, false))
                    return m_evaluation.enter(context);
                if (!assign_delta(m_delta, m_inputs, urd::resolve(m_state, context.state().context())))
                    return m_evaluation.enter(context);
                return m_evaluation.enter(context, m_delta, detail::database_workspace(context.workspace()));
            }();
            m_state.assign(context.state());
            m_inputs.assign(context.inputs());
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

    /// A context whose input changes are the differences of its input values and those of the state entered before.
    template<StateEvaluationContextConcept<Kind> Context>
    auto make_source_context(Context context)
    { return m_source.prepare(context, compared_inputs(context)); }

    template<StateEvaluationContextConcept<Kind> Context>
    auto make_target_context(Context context)
    { return m_target.prepare(context, compared_inputs(context)); }

    /// A context whose input changes `assign_inputs(delta, previous_inputs)` reports (those its inputs' producers
    /// report), true where it knows them exactly; after the atom changes.
    template<StateEvaluationContextConcept<Kind> Context, typename AssignInputs>
    auto make_source_context(Context context, const AssignInputs& assign_inputs)
    { return m_source.prepare(context, with_atoms(context, assign_inputs)); }

    template<StateEvaluationContextConcept<Kind> Context, typename AssignInputs>
    auto make_target_context(Context context, const AssignInputs& assign_inputs)
    { return m_target.prepare(context, with_atoms(context, assign_inputs)); }

private:
    template<StateEvaluationContextConcept<Kind> Context>
    static auto compared_inputs(const Context& context)
    {
        return [&context](incremental::Delta& delta, const InputValues& previous, auto previous_state)
        {
            delta.template assign<Kind>(previous_state, previous, context.state(), context.inputs());
            return true;
        };
    }

    template<StateEvaluationContextConcept<Kind> Context, typename AssignInputs>
    static auto with_atoms(const Context& context, const AssignInputs& assign_inputs)
    {
        return [&context, &assign_inputs](incremental::Delta& delta, const InputValues& previous, auto previous_state)
        {
            delta.template assign<Kind>(previous_state, context.state());
            return assign_inputs(delta, previous);
        };
    }

public:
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

}  // namespace runir::kr::description_logic::semantics

#endif
