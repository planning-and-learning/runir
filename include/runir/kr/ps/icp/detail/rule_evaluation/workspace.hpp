// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_ICP_DETAIL_RULE_EVALUATION_WORKSPACE_HPP_
#define RUNIR_KR_PS_ICP_DETAIL_RULE_EVALUATION_WORKSPACE_HPP_

#include "runir/kr/dl/semantics/interning.hpp"
#include "runir/kr/ps/compatibility.hpp"
#include "runir/kr/ps/dl/evaluation.hpp"
#include "runir/kr/ps/icp/evaluation_environment.hpp"
#include "runir/kr/ps/icp/execution_view.hpp"
#include "runir/kr/ps/icp/program_executor_data.hpp"
#include "runir/kr/ps/icp/rule_view.hpp"
#include "runir/kr/ps/program_step.hpp"
#include "runir/kr/ps/rule_evaluator_concepts.hpp"
#include "runir/kr/ps/rule_variant_view.hpp"
#include "tyr/planning/successors/successor_generator_concepts.hpp"

#include <cstddef>
#include <unordered_map>
#include <urd/repr/maps/std_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/values/dense_set.hpp>
#include <urd/store.hpp>
#include <vector>
#include <variant>

namespace runir::kr::ps::icp::detail
{

/// The original arity of an action variant, in whichever form a binding holds it (a stored action or one built).
template<typename Relation>
std::size_t original_arity(const Relation& relation)
{
    return urd::visit_view(relation,
                           [](const auto& variant)
                           {
                               return std::visit([](const auto& action)
                                                 { return tyr::formalism::visit_instantaneous(action, [](const auto& instantaneous) { return instantaneous.original_arity(); }); },
                                                 variant.variant());
                           });
}

/// Shared evaluation and history scratch; individual rule records own no buffers.
template<tyr::TaskKind Kind, runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy = runir::kr::dl::semantics::DefaultEvaluationPolicy<Kind>>
class RuleEvaluationWorkspace
{
    using Concept = runir::kr::dl::ConceptTag;
    using Denotation = runir::kr::dl::semantics::Denotation<Concept>;
    TaskContextPtr<Kind> m_task;
    ProgramView m_program;
    EvaluationEnvironment<Kind, EvaluationPolicy> m_environment;
    urd::Store<urd::sequence<urd::Store<urd::sequence<std::size_t>>>> m_reset_predecessors;
    urd::Store<urd::set<std::size_t>, urd::dense, urd::proportional_clear> m_changed;
    urd::index<Denotation> m_empty;

public:
    RuleEvaluationWorkspace(TaskContextPtr<Kind> task, ProgramView program) :
        m_task(task ? std::move(task) : throw std::invalid_argument("ICP requires a task context.")),
        m_program(program),
        m_environment(*m_task, program)
    {
        if (&program.context() != m_task->domain_context->icp_repository.get())
            throw std::invalid_argument("ICP requires a program from the domain context repository.");
        const auto planning_task = m_task->search_context->task->task();
        auto empty = m_task->dl_builder.template get_builder<Denotation>(static_cast<ygg::uint_t>(planning_task.num_objects()));
        m_empty = m_task->dl_denotation_repository->insert(*empty, m_task->dl_builder.records()).first.index();
        const auto module = program.entry_mod();
        const auto features = module.template features<Concept>();
        m_reset_predecessors.resize(features.size());
        m_changed.reserve(features.size());
        auto slots = urd::Store<urd::map<ygg::uint_t, std::size_t>, urd::stable_refs> {};
        for (std::size_t i = 0; i < features.size(); ++i)
            slots.emplace(static_cast<ygg::uint_t>(features[static_cast<std::ptrdiff_t>(i)].index().value), i);
        for (const auto& pair : module.reset_pairs())
            m_reset_predecessors.at(slots.at(static_cast<ygg::uint_t>(pair.after().index().value)))
                .push_back(slots.at(static_cast<ygg::uint_t>(pair.before().index().value)));
    }

    [[nodiscard]] const auto& get_task_context() const noexcept { return m_task; }

    [[nodiscard]] auto get_program() const noexcept { return m_program; }

    auto& get_environment() noexcept { return m_environment; }

    auto intern(urd::data<ProgramState<Kind>>& data) { return m_task->icp_execution_repository->insert(data).first; }

    ProgramStateView<Kind> initial_state(tyr::planning::StateBuilderView<Kind> state)
    {
        const auto module = m_program.entry_mod();
        auto registers = m_task->dl_builder.template scratch<runir::kr::dl::semantics::RegisterValues>();
        registers->concept_values.resize(module.template registers<Concept>().size());
        registers->role_values.resize(module.template registers<runir::kr::dl::RoleTag>().size());
        const auto stored_registers = m_task->dl_denotation_repository->insert(*registers).first;
        auto histories = checkout<Histories>(m_task->icp_control_builder);
        for (std::size_t i = 0; i < module.template features<Concept>().size(); ++i)
            histories->concepts.emplace_back() = m_empty;
        auto data = urd::data<ProgramState<Kind>> {};
        data.program = m_program.index();
        data.state = state.pack().index();
        data.memory_state = module.entry_memory_state().index();
        data.registers = stored_registers.index();
        data.histories = m_task->icp_control_repository->insert(*histories, m_task->icp_control_builder).first.index();
        return intern(data);
    }

    template<runir::kr::ps::dl::TransitionEvaluationContextConcept<IcpFamilyTag, Kind> Transition, StopConcept Stop>
    std::optional<HistoriesView>
    update_histories(ProgramStateView<Kind> state, Transition& transition, std::optional<tyr::planning::ActionBindingView<Kind>> binding, const Stop& stop)
    {
        auto histories = checkout<Histories>(m_task->icp_control_builder);
        const auto previous = state.histories().concepts();
        histories->concepts.clear();
        for (const auto concept_ : previous)
            histories->concepts.emplace_back() = concept_.index();
        const auto features = m_program.entry_mod().template features<Concept>();
        m_changed.clear();
        bool progress = !binding;
        for (std::size_t i = 0; i < features.size(); ++i)
        {
            if (stop())
                return std::nullopt;
            const auto before = evaluate<Kind>(features[static_cast<std::ptrdiff_t>(i)], transition.get_source_context());
            const auto after = evaluate<Kind>(features[static_cast<std::ptrdiff_t>(i)], transition.get_target_context());
            auto entered = m_task->dl_builder.template get_builder<Denotation>(before.num_objects());
            entered->get().copy_from(after.value());
            entered->get() -= before.value();
            if (entered->get().intersects(previous[i].value()))
                return std::nullopt;
            if (before.value() != after.value())
                m_changed.insert(i);
            if (entered->get().any())
            {
                if (binding && !progress)
                    for (std::size_t j = 0; j < original_arity(binding->relation()); ++j)
                        if (entered->get().test(static_cast<ygg::uint_t>(binding->value(j))))  // object columns: the objects' indices
                        {
                            progress = true;
                            break;
                        }
                entered->get() |= previous[i].value();
                histories->concepts[i] = m_task->dl_denotation_repository->insert(*entered, m_task->dl_builder.records()).first;
            }
        }
        if (!progress)
            return std::nullopt;
        // Reset after admission and accumulation, including predecessors entering in this step.
        for (const auto i : m_changed)
            for (const auto predecessor : m_reset_predecessors[i])
                histories->concepts[predecessor] = m_task->dl_denotation_repository->view(m_empty);
        return m_task->icp_control_repository->insert(*histories, m_task->icp_control_builder).first;
    }
};

}  // namespace runir::kr::ps::icp::detail

#endif
