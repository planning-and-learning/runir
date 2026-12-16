// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_EVALUATION_ENVIRONMENT_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_EVALUATION_ENVIRONMENT_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/module_evaluation.hpp"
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

template<tyr::TaskKind Kind, runir::kr::features::EvaluationModeTag Mode = runir::kr::features::DeltaEvaluationTag>
class EvaluationEnvironment
{
private:
    struct Invocation
    {
        ModuleView module_;
        runir::kr::description_logic::semantics::CallArgumentsView arguments;
        std::optional<CallStackView> caller;

        bool operator==(const Invocation&) const = default;
    };

    ProgramView m_program;
    /// The evaluation of the features of all modules: demand-driven, so a module evaluates only the features it reads.
    runir::kr::features::ModuleEvaluation<Kind, Mode> m_evaluation;
    /// Each module's feature roots (by its position in the program): a selected module's inputs are bound.
    urd::Store<urd::sequence<typename runir::kr::features::ModuleEvaluation<Kind, Mode>::Roots>> m_module_roots;
    /// The selected source invocation.
    std::optional<Invocation> m_invocation;

    auto& current_evaluation()
    {
        if (!m_invocation)
            throw std::logic_error("Feature evaluation requires a selected source invocation.");
        return m_evaluation;
    }

public:
    EvaluationEnvironment(runir::kr::TaskContext<Kind>& task_context, ProgramView program) :
        m_program(program),
        m_evaluation(task_context,
                     program.template features<runir::kr::features::RelationTag>(),
                     program.template features<runir::kr::description_logic::BooleanTag>(),
                     program.template features<runir::kr::description_logic::NumericalTag>())
    {
        for (const auto module_ : program.modules())
            m_module_roots.push_back(runir::kr::features::ModuleEvaluation<Kind, Mode>::make_roots(module_.relation_features(),
                                                                                                 module_.boolean_features(),
                                                                                                 module_.numerical_features()));
    }

    EvaluationEnvironment(const EvaluationEnvironment&) = delete;
    EvaluationEnvironment& operator=(const EvaluationEnvironment&) = delete;
    EvaluationEnvironment(EvaluationEnvironment&&) = delete;
    EvaluationEnvironment& operator=(EvaluationEnvironment&&) = delete;
    ~EvaluationEnvironment() = default;

    /// The evaluation of the program's features.
    auto& evaluation() noexcept { return m_evaluation; }

    void reset_source() noexcept { m_evaluation.reset_source(); }

    void reset_target() noexcept { m_evaluation.reset_target(); }

    template<urd::ViewOf<ProgramState<Kind>> S>
    void select_source(S state)
    {
        // The invocation is the interned module, arguments and caller its state reads (a state being built holds them
        // interned: urd::interned_view).
        const auto caller = call_stack(state);
        const auto invocation = urd::visit_view(state.module_state(),
                                                [&](const auto& module_)
                                                { return Invocation { urd::interned_view(module_.mod()), urd::interned_view(module_.arguments()), caller }; });
        if (m_invocation == invocation)
            return;
        const auto found = std::ranges::find(m_program.modules(), invocation.module_);
        if (found == m_program.modules().end())
            throw std::invalid_argument("Feature evaluation requires a module from the prepared program.");
        m_evaluation.invalidate();
        if (!m_invocation || m_invocation->module_ != invocation.module_)
            m_evaluation.select(m_module_roots[static_cast<std::ptrdiff_t>(std::ranges::distance(m_program.modules().begin(), found))]);
        m_invocation = invocation;
    }

    /// Contexts borrow stored register and argument data. Cache invalidation remains explicit. A state of another
    /// program is rejected by select_source (its module is not one of the program's).
    template<urd::ViewOf<ProgramState<Kind>> S>
    auto make_state_context(runir::kr::TaskContext<Kind>& task_context, S state)
    {
        if (&state.context() != task_context.execution_repository.get())
            throw std::invalid_argument("EvaluationEnvironment requires an execution state from the selected task.");
        select_source(state);
        const auto planning = planning_state(state);
        return urd::visit_view(state.module_state(),
                               [&](const auto& activation)
                               { return make_state_context(task_context, planning, activation.arguments(), activation.registers()); });
    }

    /// Over a planning state, its module's arguments and registers, each as read (a view, or a state builder's child).
    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    auto make_state_context(runir::kr::TaskContext<Kind>& task_context, S state, const A& arguments, const R& registers)
    { return current_evaluation().make_source_context(task_context, state, arguments, registers); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    auto make_call_context(runir::kr::TaskContext<Kind>& task_context, S state, const A& arguments, const R& registers)
    { return m_evaluation.make_call_context(task_context, state, arguments, registers); }

    /// From a source to a target planning state, each of either kind (registered, or being built).
    template<tyr::planning::StateBuilderViewConcept<Kind> S, tyr::planning::StateBuilderViewConcept<Kind> U, typename A, typename R, typename T>
    auto make_transition_context(runir::kr::TaskContext<Kind>& task_context,
                                 S source_state,
                                 U target_state,
                                 const A& arguments,
                                 const R& source_registers,
                                 const T& target_registers)
    {
        auto& evaluation = current_evaluation();
        return runir::kr::policy::make_transition_evaluation_context<Kind>(
            evaluation.make_source_context(task_context, source_state, arguments, source_registers),
            evaluation.make_target_context(task_context, target_state, arguments, target_registers));
    }
};

}  // namespace runir::kr::policy

#endif
