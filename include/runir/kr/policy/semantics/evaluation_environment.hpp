// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_EVALUATION_ENVIRONMENT_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_EVALUATION_ENVIRONMENT_HPP_

#include "runir/kr/dl/semantics/denotation_repository.hpp"
#include "runir/kr/dl/semantics/evaluation_policy.hpp"
#include "runir/kr/dl/semantics/evaluation_storage.hpp"
#include "runir/kr/dl/semantics/register_values_view_concepts.hpp"
#include "runir/kr/dl/semantics/state_evaluation_context.hpp"
#include "runir/kr/policy/semantics/transition_evaluation_context.hpp"
#include "runir/kr/policy/semantics/execution_storage.hpp"
#include "runir/kr/policy/semantics/execution_view.hpp"
#include "runir/kr/policy/syntax/program_view.hpp"
#include "runir/kr/task_context.hpp"

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>

namespace runir::kr::policy
{

template<tyr::TaskKind Kind, runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy = runir::kr::dl::semantics::DeltaEvaluationPolicy<Kind>>
class EvaluationEnvironment
{
private:
    struct ModuleEvaluation
    {
        ModuleView module_;
        EvaluationPolicy policy;

        ModuleEvaluation(const tyr::planning::Task<Kind>& task,
                         ModuleView module,
                         std::span<const runir::kr::dl::semantics::incremental::EvaluationRoot> roots) :
            module_(module),
            policy(task, roots)
        {
        }
    };

    struct Invocation
    {
        ModuleView module_;
        runir::kr::dl::semantics::CallArgumentsView arguments;
        std::optional<CallStackView> caller;

        bool operator==(const Invocation&) const = default;
    };

    runir::kr::dl::semantics::Builder* m_dl_builder;
    runir::kr::dl::semantics::DenotationRepository* m_dl_denotation_repository;
    policy::ExecutionRepository<Kind>* m_execution_repository;
    runir::kr::dl::semantics::EvaluationStorage m_dl_storage;
    runir::kr::dl::semantics::EvaluationStorage m_dl_target_storage;
    runir::kr::dl::semantics::DenotationCaches m_call_caches;
    ProgramView m_program;
    urd::Store<urd::sequence<ModuleEvaluation>> m_modules;
    ModuleEvaluation* m_current = nullptr;
    std::optional<Invocation> m_invocation;

    auto& current_policy()
    {
        if (!m_current)
            throw std::logic_error("Feature evaluation requires a selected source invocation.");
        return m_current->policy;
    }

public:
    EvaluationEnvironment(runir::kr::TaskContext<Kind>& task_context, ProgramView program) :
        m_dl_builder(&task_context.dl_builder),
        m_dl_denotation_repository(task_context.dl_denotation_repository.get()),
        m_execution_repository(task_context.execution_repository.get()),
        m_dl_storage(*m_dl_denotation_repository),
        m_dl_target_storage(*m_dl_denotation_repository),
        m_program(program)
    {
        m_modules.reserve(program.modules().size());
        auto roots = urd::Store<urd::sequence<runir::kr::dl::semantics::incremental::EvaluationRoot>> {};
        for (const auto module_ : program.modules())
        {
            roots.clear();
            const auto append = [&]<typename FeatureTag>()
            {
                for (const auto feature : module_.template features<FeatureTag>())
                    roots.emplace_back(std::visit([](auto concrete) { return concrete.feature(); }, feature.variant()));
            };
            append.template operator()<runir::kr::dl::ConceptTag>();
            append.template operator()<runir::kr::dl::RoleTag>();
            append.template operator()<runir::kr::dl::BooleanTag>();
            append.template operator()<runir::kr::dl::NumericalTag>();
            append.template operator()<runir::kr::features::QueryFeature>();
            m_modules.emplace_back(*task_context.search_context->task, module_, roots);
        }
    }

    EvaluationEnvironment(const EvaluationEnvironment&) = delete;
    EvaluationEnvironment& operator=(const EvaluationEnvironment&) = delete;
    EvaluationEnvironment(EvaluationEnvironment&&) = default;
    EvaluationEnvironment& operator=(EvaluationEnvironment&&) = delete;
    ~EvaluationEnvironment() = default;

    auto& dl_caches() noexcept { return m_dl_storage.caches(); }

    auto& dl_target_caches() noexcept { return m_dl_target_storage.caches(); }

    void reset_source() noexcept
    {
        m_call_caches.reset_dynamic();
        m_dl_storage.reset_dynamic();
        if (m_current)
            m_current->policy.reset_source();
    }

    void reset_target() noexcept
    {
        m_dl_target_storage.reset_dynamic();
        if (m_current)
            m_current->policy.reset_target();
    }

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
        const auto found = std::ranges::find(m_modules, invocation.module_, &ModuleEvaluation::module_);
        if (found == m_modules.end())
            throw std::invalid_argument("Feature evaluation requires a module from the prepared program.");
        m_current = &*found;
        m_current->policy.invalidate();
        m_invocation = invocation;
    }

    /// Contexts borrow stored register and argument data. Cache invalidation remains explicit. A state of another
    /// program is rejected by select_source (its module is not one of the program's).
    template<urd::ViewOf<ProgramState<Kind>> S>
    auto make_state_context(S state)
    {
        if (&state.context() != m_execution_repository)
            throw std::invalid_argument("EvaluationEnvironment requires an execution state from the selected task.");
        select_source(state);
        const auto planning = planning_state(state);
        return urd::visit_view(state.module_state(),
                               [&](const auto& activation) { return make_state_context(planning, activation.arguments(), activation.registers()); });
    }

    /// Over a planning state, its module's arguments and registers, each as read (a view, or a state builder's child).
    template<tyr::planning::StateBuilderViewConcept<Kind> S,
             urd::ReadsAs<runir::kr::dl::semantics::CallArguments> A,
             urd::ReadsAs<runir::kr::dl::semantics::RegisterValues> R>
    auto make_state_context(S state, const A& arguments, const R& registers)
    {
        using StateDlContext = runir::kr::dl::semantics::StateEvaluationContext<Kind, S>;
        auto context = StateDlContext(std::move(state), *m_dl_builder, m_dl_storage, urd::interned_view(arguments), registers);
        return current_policy().make_source_context(std::move(context));
    }

    /// Call argument roots enter task storage directly; their intermediates use
    /// the ordinary source storage. Argument inputs already belong to this task.
    template<tyr::planning::StateBuilderViewConcept<Kind> S,
             urd::ReadsAs<runir::kr::dl::semantics::CallArguments> A,
             urd::ReadsAs<runir::kr::dl::semantics::RegisterValues> R>
    auto make_call_context(S state, const A& read_arguments, const R& registers)
    {
        const auto arguments = urd::interned_view(read_arguments);
        if (&arguments.context() != m_dl_denotation_repository)
            throw std::invalid_argument("Call argument evaluation requires arguments from the selected task repository.");
        using StateDlContext = runir::kr::dl::semantics::StateEvaluationContext<Kind, S>;
        return StateDlContext(std::move(state), *m_dl_builder, m_call_caches, *m_dl_denotation_repository, m_dl_storage, arguments, registers);
    }

    /// From a source to a target planning state, each of either kind (registered, or being built).
    template<tyr::planning::StateBuilderViewConcept<Kind> S,
             tyr::planning::StateBuilderViewConcept<Kind> U,
             urd::ReadsAs<runir::kr::dl::semantics::CallArguments> A,
             urd::ReadsAs<runir::kr::dl::semantics::RegisterValues> R,
             urd::ReadsAs<runir::kr::dl::semantics::RegisterValues> T>
    auto make_transition_context(S source_state, U target_state, const A& read_arguments, const R& source_registers, const T& target_registers)
    {
        const auto arguments = urd::interned_view(read_arguments);
        auto source =
            runir::kr::dl::semantics::StateEvaluationContext<Kind, S>(std::move(source_state), *m_dl_builder, m_dl_storage, arguments, source_registers);
        auto target =
            runir::kr::dl::semantics::StateEvaluationContext<Kind, U>(std::move(target_state), *m_dl_builder, m_dl_target_storage, arguments, target_registers);
        return runir::kr::policy::make_transition_evaluation_context<Kind>(current_policy().make_source_context(std::move(source)),
                                                                      current_policy().make_target_context(std::move(target)));
    }
};

}  // namespace runir::kr::policy

#endif
