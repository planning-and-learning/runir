// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_EVALUATION_ENVIRONMENT_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_EVALUATION_ENVIRONMENT_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/evaluator.hpp"
#include "runir/kr/policy/semantics/transition_evaluation_context.hpp"
#include "runir/kr/policy/semantics/execution_storage.hpp"
#include "runir/kr/policy/semantics/execution_view.hpp"
#include "runir/kr/policy/syntax/program_view.hpp"
#include "runir/kr/task_context.hpp"

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <utility>

namespace runir::kr::policy
{

/// The evaluation of a program's features (docs/evaluation/joint-evaluation.rst): a source evaluator, for source states
/// and calls (a call is a new scope in it), and a target evaluator, for target states. A rule compares a feature's
/// source and target values, so both must live at once.
template<tyr::TaskKind Kind, runir::kr::features::EvaluationModeTag Mode = runir::kr::features::DeltaEvaluationTag>
class EvaluationEnvironment
{
private:
    ProgramView m_program;
    runir::kr::features::Evaluator<Kind, Mode> m_source;
    runir::kr::features::Evaluator<Kind, Mode> m_target;

public:
    EvaluationEnvironment(runir::kr::TaskContext<Kind>& task_context, ProgramView program) : m_program(program), 
        m_source(*task_context.search_context->state_repository, *task_context.value_repository),
        m_target(*task_context.search_context->state_repository, *task_context.value_repository)
    {
    }

    EvaluationEnvironment(const EvaluationEnvironment&) = delete;
    EvaluationEnvironment& operator=(const EvaluationEnvironment&) = delete;
    EvaluationEnvironment(EvaluationEnvironment&&) = delete;
    EvaluationEnvironment& operator=(EvaluationEnvironment&&) = delete;
    ~EvaluationEnvironment() = default;

    /// Rejects a state whose module is not one of the program's.
    template<urd::ViewOf<ProgramState<Kind>> S>
    void select_source(S state)
    {
        const auto module_ = urd::visit_view(state.module_state(), [](const auto& module_state) { return urd::interned_view(module_state.mod()); });
        if (std::ranges::find(m_program.modules(), module_) == m_program.modules().end())
            throw std::invalid_argument("Feature evaluation requires a module from the prepared program.");
    }

    /// A source state's context: contexts borrow its stored register and argument data. A state of another program is
    /// rejected (select_source).
    template<urd::ViewOf<ProgramState<Kind>> S>
    auto make_state_context(runir::kr::TaskContext<Kind>& task_context, S state)
    {
        if (&state.context() != task_context.execution_repository.get())
            throw std::invalid_argument("EvaluationEnvironment requires an execution state from the selected task.");
        select_source(state);
        const auto planning = planning_state(state);
        return urd::visit_view(state.module_state(),
                               [&](const auto& activation)
                               { return make_state_context(planning, activation.arguments(), activation.registers()); });
    }

    /// Over a planning state, its module's arguments and registers, each as read (a view, or a state builder's child).
    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    auto make_state_context(S state, const A& arguments, const R& registers)
    { return m_source.make_context(state, arguments, registers); }

    /// A call's context: a new scope in the source evaluator.
    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    auto make_call_context(S state, const A& arguments, const R& registers)
    { return m_source.make_context(state, arguments, registers); }

    /// From a source to a target planning state, each of either kind (registered, or being built).
    template<tyr::planning::StateBuilderViewConcept<Kind> S, tyr::planning::StateBuilderViewConcept<Kind> U, typename A, typename R, typename T>
    auto make_transition_context(S source_state,
                                 U target_state,
                                 const A& arguments,
                                 const R& source_registers,
                                 const T& target_registers)
    {
        return TransitionEvaluationContext<Kind>(m_source.make_context(source_state, arguments, source_registers),
                                                 m_target.make_context(target_state, arguments, target_registers));
    }
};

}  // namespace runir::kr::policy

#endif
