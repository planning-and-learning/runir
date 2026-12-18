// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_EXECUTION_STORAGE_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_EXECUTION_STORAGE_HPP_

#include "runir/kr/features/semantics/evaluation.hpp"
#include "runir/kr/policy/semantics/execution_repository.hpp"
#include "runir/kr/policy/semantics/execution_storage_detail.hpp"
#include "runir/kr/policy/semantics/execution_builder.hpp"
#include "runir/kr/policy/semantics/execution_data.hpp"
#include "runir/kr/policy/semantics/execution_view.hpp"
#include "runir/kr/policy/syntax/program_view.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/task_context.hpp"
#include "tyr/planning/successors/successor_generator_concepts.hpp"

#include <concepts>
#include <optional>
#include <stdexcept>
#include <tyr/formalism/declarations.hpp>
#include <tyr/planning/axioms/axiom_evaluator.hpp>
#include <tyr/planning/environments/deterministic/successors/successor_builder.hpp>
#include <tyr/planning/environments/deterministic/successors/successor_view.hpp>
#include <tyr/planning/nodes/node_builder.hpp>
#include <tyr/planning/nodes/node_view.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/successors/successor_generator.hpp>
#include <urd/repr/slots/slots.hpp>
#include <urd/store.hpp>
#include <utility>
#include <yggdrasil/formalism/row_view.hpp>

namespace runir::kr::policy
{

/// A program state's planning state, read: an interned program state's (registered, packed) unpacked; a stored one's
/// (always built: ExecutionStorage::store) its builder's view.
template<tyr::TaskKind Kind>
tyr::planning::SharedStateBuilderView<Kind> planning_state(ProgramStateView<Kind> state)
{ return state.state().unpack(); }

template<tyr::TaskKind Kind>
tyr::planning::StateBuilderView<Kind> planning_state(const ProgramStateBuilderView<Kind>& state)
{ return urd::built_view(state.state()); }

/// A program state's call stack: its top frame, interned in either storage (frames are never built).
template<tyr::TaskKind Kind>
std::optional<CallStackView> call_stack(ProgramStateView<Kind> state)
{ return state.call_stack(); }

template<tyr::TaskKind Kind>
std::optional<CallStackView> call_stack(const ProgramStateBuilderView<Kind>& state)
{
    const auto frame = state.call_stack();
    return frame.has_value() ? std::optional(urd::interned_view(*frame)) : std::nullopt;
}

/// How the expander and the search hold program states, whatever the memorization mode: each a builder of its own,
/// drawn from pools. What must persist (a mode's retained states, a step's target read from Python) is interned by
/// urd's insert of the builder (its built children with it). Call frames and their saved activations are
/// interned when a call occurs. Returned states and handles must be released before this storage is destroyed.
template<tyr::TaskKind Kind>
class ExecutionStorage
{
    /// The last successor (successor()): its state, closed under the axioms and registered nowhere, is lent until the next,
    /// which is written into the same builder.
    tyr::planning::NodeBuilder<Kind> m_successor;
    /// The pools the program states' built children come from (urd::handle), each declared before what holds its
    /// handles, so that it outlives them: registers, then activations (module states), then program states. Their
    /// planning states are state builders of the task's state repository (its parts drawn from its pools).
    urd::Store<urd::slots<runir::kr::features::ValueRowBuilder>> m_registers;
    urd::Store<urd::slots<urd::builder<ModuleState, ControlRepository>>> m_module_states;
    urd::Store<urd::slots<urd::builder<ProgramState<Kind>, policy::ExecutionRepository<Kind>>>> m_program_states;
    /// The frame being saved: its activation is built from the pools above, so it is this storage's own (a context's
    /// builder outlives the storage).
    urd::Store<urd::slots<urd::builder<CallStack, ControlRepository>>> m_frames;
    runir::kr::TaskContextPtr<Kind> m_context;
    ProgramView m_program;

public:
    using StoredState = StoredProgramState<Kind>;
    using StateView = ProgramStateBuilderView<Kind>;
    using PlanningState = tyr::planning::StateBuilderView<Kind>;
    /// Its successors' nodes: borrowed from its scratch node until the next successor() call.
    using PlanningNode = tyr::planning::NodeBuilderView<Kind>;

    ExecutionStorage(runir::kr::TaskContextPtr<Kind> context, ProgramView program) : m_context(std::move(context)), m_program(program) {}

    [[nodiscard]] StateView view(const StoredState& state) const noexcept { return urd::resolve(*state, *m_context->execution_repository); }

    StoredState retain(StateView state) { return store(planning_state(state), state.module_state(), call_stack(state)); }

    /// A row as written (registers, call arguments), read through the value repository (not interned).
    auto registers(const runir::kr::features::ValueRowBuilder& row) { return urd::resolve(row, *m_context->value_repository); }

    /// A program state in this activation (as read: an interned one shared, a built one copied into a builder of its
    /// own), with this planning state (copied into a builder of its own) and call stack (interned).
    template<tyr::planning::StateBuilderViewConcept<Kind> S, urd::ReadsAs<ModuleState> M>
    StoredState store(const S& planning_state, const M& module_state, std::optional<CallStackView> caller)
    {
        auto result = program_state(planning_state, caller);
        urd::visit_view(
            module_state,
            [&](const auto& activation)
            {
                if constexpr (std::same_as<std::remove_cvref_t<decltype(activation)>, ModuleStateView>)
                    result->module_state = activation;
                else
                    write_activation(result->module_state,
                                     activation.mod(),
                                     activation.memory_state(),
                                     activation.registers(),
                                     activation.arguments(),
                                     urd::interned_view(activation.histories()));
            });
        return result;
    }

    /// A program state in a new activation of these parts, each as read (its registers and arguments copied into builders
    /// of their own, its other parts interned).
    template<tyr::planning::StateBuilderViewConcept<Kind> S,
             urd::ReadsAs<Module> M,
             urd::ReadsAs<policy::MemoryState> Memory,
             urd::ReadsAs<runir::kr::features::ValueRow> R,
             urd::ReadsAs<runir::kr::features::ValueRow> A>
    StoredState store(const S& planning_state,
                      const M& module_,
                      const Memory& memory_state,
                      const R& registers,
                      const A& arguments,
                      HistoriesView histories,
                      std::optional<CallStackView> caller)
    {
        auto result = program_state(planning_state, caller);
        write_activation(result->module_state, module_, memory_state, registers, arguments, histories);
        return result;
    }

    StoredState initial_state(const tyr::planning::StateBuilderView<Kind>& state)
    {
        const auto entry = m_program.entry_mod();
        auto empty = detail::empty_registers(*m_context, entry);
        auto arguments = detail::no_arguments(*m_context);
        return store(state,
                     entry,
                     entry.entry_memory_state(),
                     registers(*empty),
                     registers(*arguments),
                     detail::fresh_histories(*m_context, entry),
                     std::optional<CallStackView>());
    }

    /// Continue from an interned program state of this task and program.
    StoredState start_state(ProgramStateView<Kind> state) { return store(planning_state(state), state.module_state(), call_stack(state)); }

    /// The caller's frame, interned: its activation, returning to `return_state`, the call rule and its effect features'
    /// values at the call, and its own caller.
    CallStackView save_caller(ProgramStateBuilderView<Kind> state, MemoryStateView return_state, RuleView<CallTag> rule, runir::kr::features::ValueRowView values)
    {
        auto frame = m_frames.make_shared();
        urd::visit_view(state.module_state(),
                        [&](const auto& activation)
                        {
                            write_activation(frame->module_state,
                                             activation.mod(),
                                             return_state,
                                             activation.registers(),
                                             activation.arguments(),
                                             urd::interned_view(activation.histories()));
                        });
        frame->rule = rule;
        frame->values = values;
        frame->caller.reset();
        if (const auto caller = call_stack(state); caller.has_value())
            frame->caller.emplace() = caller->index();
        return m_context->control_repository->insert(*frame, m_context->control_builder).first;
    }

    /// The returned state borrows scratch storage until the next successor() call.
    /// Consume or copy it before then; the source must not borrow this same scratch storage.
    /// Of the node of `actions`: closed under the axioms, registered nowhere. Written into the scratch node, its state
    /// builder reused in place (its buffers kept), so a warm call allocates nothing.
    template<ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    PlanningNode successor(const tyr::planning::ApplicableActions<Kind>& actions, Binding binding)
    {
        auto& search = *m_context->search_context;
        auto& repository = *search.state_repository;
        auto generated = tyr::planning::SuccessorBuilder<tyr::DeterministicTag, Kind> {};
        urd::builder_of(m_successor.state, [&repository]() -> tyr::planning::StateBuilderHandle<Kind> { return repository.state_builder(); });
        auto& reached = urd::builder_of(generated.node, repository.builders());
        reached.state = std::move(std::get<tyr::planning::StateBuilderHandle<Kind>>(m_successor.state));
        // A state generated into is new: it has no index, whatever the builder held before.
        urd::built(reached.state).set(urd::index<tyr::planning::State<Kind>> {});
        if (!search.successor_generator->generate_successor(actions, binding, repository, generated))
            throw std::invalid_argument("successor: the binding's transition cannot happen in the node's state.");
        search.axiom_evaluator->extend(generated, repository);
        m_successor = std::exchange(urd::built(generated.node), {});
        return PlanningNode(&m_successor, &repository);
    }

private:
    /// A program state of this planning state (copied into a builder of its own) and call stack, its activation to write.
    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    StoredState program_state(const S& planning_state, std::optional<CallStackView> caller)
    {
        auto result = m_program_states.make_shared();
        // Assign into the destination's existing builders and buffers so released pool slots retain their capacity.
        auto& repository = *m_context->search_context->state_repository;
        urd::builder_of(result->state, [&repository] { return repository.state_builder(); }).assign(planning_state);
        result->call_stack.reset();
        if (caller.has_value())
            result->call_stack.emplace() = caller->index();
        return result;
    }

    /// An activation of these parts, each as read, into `target`: a builder of its own, its registers and arguments copied
    /// into theirs, its other parts interned (urd::copy_child).
    template<urd::ReadsAs<Module> M,
             urd::ReadsAs<policy::MemoryState> Memory,
             urd::ReadsAs<runir::kr::features::ValueRow> R,
             urd::ReadsAs<runir::kr::features::ValueRow> A>
    void write_activation(urd::child<ModuleState, ControlRepository>& target,
                          const M& module_,
                          const Memory& memory_state,
                          const R& registers,
                          const A& arguments,
                          HistoriesView histories)
    {
        auto& activation = urd::builder_of(target, m_module_states);
        urd::copy_child(activation.mod, module_);
        urd::copy_child(activation.memory_state, memory_state);
        runir::kr::features::assign_row(urd::builder_of(activation.registers, m_registers), registers);
        runir::kr::features::assign_row(urd::builder_of(activation.arguments, m_registers), arguments);
        urd::copy_child(activation.histories, histories);
    }
};

#ifndef RUNIR_HEADER_INSTANTIATION

extern template class ExecutionStorage<tyr::GroundTag>;
extern template class ExecutionStorage<tyr::LiftedTag>;

#endif

}  // namespace runir::kr::policy

#endif
