// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_EXECUTION_STORAGE_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_EXECUTION_STORAGE_HPP_

#include "runir/kr/description_logic/semantics/evaluation.hpp"
#include "runir/kr/description_logic/semantics/interning.hpp"
#include "runir/kr/description_logic/semantics/register_values_view_concepts.hpp"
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

template<typename Storage>
using StorageStoredState = typename Storage::StoredState;

template<typename Storage>
using StorageStateView = typename Storage::StateView;

/// A program state's planning state as its storage holds it, read: an interned program state's (registered, packed)
/// unpacked; a transient one's (always built: TransientExecutionStorage::store) its builder's view.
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

/// Shared execution operations; each storage chooses its own owned handles and borrowed views, and the planning states
/// its successors are generated from (PlanningState).
template<typename Storage, typename Kind>
concept ExecutionStorageConcept = requires(Storage& storage,
                                           const Storage& const_storage,
                                           tyr::planning::SharedStateBuilderView<Kind> initial,
                                           const StorageStoredState<Storage>& stored,
                                           StorageStateView<Storage> state,
                                           ModuleView module_,
                                           MemoryStateView memory,
                                           RuleView<CallTag> call_rule,
                                           ModuleStateView module_state,
                                           urd::data<runir::kr::description_logic::semantics::RegisterValues>& registers,
                                           runir::kr::description_logic::semantics::RegisterValuesView saved_registers,
                                           runir::kr::description_logic::semantics::CallArgumentsView arguments,
                                           HistoriesView histories,
                                           std::optional<CallStackView> caller,
                                           const typename Storage::PlanningState& planning_state,
                                           const tyr::planning::ApplicableActions<Kind>& planning_actions,
                                           tyr::formalism::ActionRowView binding,
                                           tyr::planning::ActionBindingView<Kind> borrowed_binding) {
    requires tyr::TaskKind<Kind>;
    requires std::copyable<StorageStoredState<Storage>>;
    requires urd::ViewOf<StorageStateView<Storage>, ProgramState<Kind>>;
    { storage.initial_state(initial) } -> std::same_as<StorageStoredState<Storage>>;
    { storage.start_state(std::declval<ProgramStateView<Kind>>()) } -> std::same_as<StorageStoredState<Storage>>;
    { const_storage.view(stored) } -> std::same_as<StorageStateView<Storage>>;
    { storage.retain(state) } -> std::same_as<StorageStoredState<Storage>>;
    { storage.registers(registers) } -> urd::ReadsAs<runir::kr::description_logic::semantics::RegisterValues>;
    { storage.store(planning_state, module_, memory, storage.registers(registers), arguments, histories, caller) } -> std::same_as<StorageStoredState<Storage>>;
    { storage.store(initial, module_, memory, saved_registers, arguments, histories, caller) } -> std::same_as<StorageStoredState<Storage>>;
    { storage.store(initial, module_state, caller) } -> std::same_as<StorageStoredState<Storage>>;
    { storage.save_caller(state, memory, call_rule, arguments) } -> std::same_as<CallStackView>;
    { storage.materialize(state) } -> std::same_as<ProgramStateView<Kind>>;
    { storage.successor(planning_actions, binding) } -> std::same_as<typename Storage::PlanningNode>;
    { storage.successor(planning_actions, borrowed_binding) } -> std::same_as<typename Storage::PlanningNode>;
};

/// Emission consumes this storage's source view; matching may inspect other program-state views.
template<typename State, typename Storage>
concept ExecutionStateViewConcept = std::same_as<State, StorageStateView<Storage>>;

/// Repository-backed construction used when the full explored graph is retained.
template<tyr::TaskKind Kind>
class InternedExecutionStorage
{
    runir::kr::TaskContextPtr<Kind> m_context;
    ProgramView m_program;

public:
    using StoredState = ProgramStateView<Kind>;
    using StateView = ProgramStateView<Kind>;
    using PlanningState = tyr::planning::SharedStateBuilderView<Kind>;
    /// Its successors' nodes: registered, owned.
    using PlanningNode = tyr::planning::OwnedNodeBuilderView<Kind>;

    InternedExecutionStorage(runir::kr::TaskContextPtr<Kind> context, ProgramView program) : m_context(std::move(context)), m_program(program) {}

    runir::kr::description_logic::semantics::RegisterValuesView registers(urd::data<runir::kr::description_logic::semantics::RegisterValues>& data)
    { return m_context->description_logic_denotation_repository->insert(data).first; }

    [[nodiscard]] StateView view(StoredState state) const noexcept { return state; }

    [[nodiscard]] StoredState retain(StateView state) const noexcept { return state; }

    /// A program state in this activation: its planning state (registered) and call stack, the activation shared.
    StoredState store(const tyr::planning::StateBuilderView<Kind>& planning_state, ModuleStateView module_state, std::optional<CallStackView> caller)
    {
        auto& builder = m_context->execution_builder;
        auto program_state = builder.template checkout<ProgramState<Kind>>();
        program_state->state = planning_state.pack().index();
        program_state->module_state = module_state;
        if (caller.has_value())
            program_state->call_stack.emplace() = caller->index();
        return m_context->execution_repository->insert(*program_state, builder).first;
    }

    /// A program state in a new activation of these parts (each interned).
    StoredState store(const tyr::planning::StateBuilderView<Kind>& planning_state,
                      ModuleView module_,
                      MemoryStateView memory_state,
                      runir::kr::description_logic::semantics::RegisterValuesView registers,
                      runir::kr::description_logic::semantics::CallArgumentsView arguments,
                      HistoriesView histories,
                      std::optional<CallStackView> caller)
    { return store(planning_state, activation(module_, memory_state, registers, arguments, histories), caller); }

    StoredState initial_state(const tyr::planning::StateBuilderView<Kind>& state)
    {
        const auto entry = m_program.entry_mod();
        auto empty = m_context->description_logic_builder.template scratch<runir::kr::description_logic::semantics::RegisterValues>();
        empty->concept_values.resize(entry.template registers<runir::kr::description_logic::ConceptTag>().size());
        empty->role_values.resize(entry.template registers<runir::kr::description_logic::RoleTag>().size());
        auto arguments = m_context->description_logic_builder.template scratch<runir::kr::description_logic::semantics::CallArguments>();
        return store(state,
                     entry,
                     entry.entry_memory_state(),
                     registers(*empty),
                     m_context->description_logic_denotation_repository->insert(*arguments).first,
                     detail::fresh_histories(*m_context, entry),
                     std::optional<CallStackView>());
    }

    /// Continue from an interned program state of this task and program.
    [[nodiscard]] StoredState start_state(ProgramStateView<Kind> state) const noexcept { return state; }

    ProgramStateView<Kind> materialize(ProgramStateView<Kind> state) { return state; }

    /// The caller's frame: its activation, returning to `return_state`, the call rule and its effect features' values
    /// at the call, and its own caller.
    CallStackView save_caller(ProgramStateView<Kind> state, MemoryStateView return_state, RuleView<CallTag> rule, runir::kr::description_logic::semantics::CallArgumentsView values)
    {
        const auto current = state.module_state();
        auto& builder = m_context->control_builder;
        auto frame = builder.template checkout<CallStack>();
        frame->module_state = activation(current.mod(), return_state, current.registers(), current.arguments(), current.histories());
        frame->rule = rule;
        frame->values = values;
        if (const auto caller = state.call_stack(); caller.has_value())
            frame->caller.emplace() = caller->index();
        return m_context->control_repository->insert(*frame, builder).first;
    }

    /// The successor by `binding` of the node of `actions` (its applicable actions), closed under the axioms unless a
    /// state of its identity is registered already, registered.
    template<ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    PlanningNode successor(const tyr::planning::ApplicableActions<Kind>& actions, Binding binding)
    {
        auto& search = *m_context->search_context;
        auto& repository = *search.state_repository;
        auto generated = tyr::planning::SuccessorBuilder<tyr::DeterministicTag, Kind> {};
        auto reached = repository.state_builder();
        reached->parent = actions.node().state().unpack();
        urd::builder_of(generated.node, repository.builders()).state = std::move(reached);
        if (!search.successor_generator->generate_successor(actions, binding, repository, generated))
            throw std::invalid_argument("successor: the binding's transition cannot happen in the node's state.");
        repository.find(generated);
        search.axiom_evaluator->extend(generated, repository);
        // Its state registered (as its changes to its parent), its label not: a node keeps no label.
        if (auto& registered = tyr::planning::state_of(generated); registered.index.is_none())
            repository.insert(registered);
        return PlanningNode(std::exchange(urd::built(generated.node), {}), &repository);
    }

private:
    /// The activation of these parts, interned.
    ModuleStateView activation(ModuleView module_,
                               MemoryStateView memory_state,
                               runir::kr::description_logic::semantics::RegisterValuesView registers,
                               runir::kr::description_logic::semantics::CallArgumentsView arguments,
                               HistoriesView histories)
    {
        auto& builder = m_context->control_builder;
        auto activation = builder.template checkout<ModuleState>();
        activation->mod = module_;
        activation->memory_state = memory_state;
        activation->registers = registers;
        activation->arguments = arguments;
        activation->histories = histories;
        return m_context->control_repository->insert(*activation, builder).first;
    }
};

/// Pooled per-state construction used by NONE and CHOICE. Selected output paths and
/// CHOICE sources with Choose obligations are materialized in the task repositories.
/// Call arguments and their final denotations are always interned in the task repository.
/// Caller frames and their saved registers are interned only when a call occurs.
/// Returned transient states and handles must be released before this storage is destroyed.
template<tyr::TaskKind Kind>
class TransientExecutionStorage
{
    /// The last successor (successor()): its state, closed under the axioms and registered nowhere, is lent until the next,
    /// which is written into the same builder.
    tyr::planning::NodeBuilder<Kind> m_successor;
    /// The pools the program states' built children come from (urd::handle), each declared before what holds its
    /// handles, so that it outlives them: registers, then activations (module states), then program states. Their
    /// planning states are state builders of the task's state repository (its parts drawn from its pools).
    urd::Store<urd::slots<urd::builder<runir::kr::description_logic::semantics::RegisterValues, runir::kr::description_logic::semantics::DenotationRepository>>> m_registers;
    urd::Store<urd::slots<urd::builder<ModuleState, ControlRepository>>> m_module_states;
    urd::Store<urd::slots<urd::builder<ProgramState<Kind>, policy::ExecutionRepository<Kind>>>> m_program_states;
    /// The frame being saved: its activation is built from the pools above, so it is this storage's own (a context's
    /// builder outlives the storage).
    urd::Store<urd::slots<urd::builder<CallStack, ControlRepository>>> m_frames;
    runir::kr::TaskContextPtr<Kind> m_context;
    ProgramView m_program;

public:
    using StoredState = std::shared_ptr<urd::builder<ProgramState<Kind>, policy::ExecutionRepository<Kind>>>;
    using StateView = ProgramStateBuilderView<Kind>;
    using PlanningState = tyr::planning::StateBuilderView<Kind>;
    /// Its successors' nodes: borrowed from its scratch node until the next successor() call.
    using PlanningNode = tyr::planning::NodeBuilderView<Kind>;

    TransientExecutionStorage(runir::kr::TaskContextPtr<Kind> context, ProgramView program) : m_context(std::move(context)), m_program(program) {}

    [[nodiscard]] StateView view(const StoredState& state) const noexcept { return urd::resolve(*state, *m_context->execution_repository); }

    StoredState retain(StateView state) { return store(planning_state(state), state.module_state(), call_stack(state)); }

    runir::kr::description_logic::semantics::RegisterValuesDataView registers(const urd::data<runir::kr::description_logic::semantics::RegisterValues>& data)
    { return urd::resolve(data, *m_context->description_logic_denotation_repository); }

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

    /// A program state in a new activation of these parts, each as read (its registers copied into a builder of their
    /// own, its other parts interned).
    template<tyr::planning::StateBuilderViewConcept<Kind> S,
             urd::ReadsAs<Module> M,
             urd::ReadsAs<policy::MemoryState> Memory,
             urd::ReadsAs<runir::kr::description_logic::semantics::RegisterValues> R,
             urd::ReadsAs<runir::kr::description_logic::semantics::CallArguments> A>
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
        auto empty = m_context->description_logic_builder.template scratch<runir::kr::description_logic::semantics::RegisterValues>();
        empty->concept_values.resize(entry.template registers<runir::kr::description_logic::ConceptTag>().size());
        empty->role_values.resize(entry.template registers<runir::kr::description_logic::RoleTag>().size());
        auto arguments = m_context->description_logic_builder.template scratch<runir::kr::description_logic::semantics::CallArguments>();
        return store(state,
                     entry,
                     entry.entry_memory_state(),
                     registers(*empty),
                     m_context->description_logic_denotation_repository->insert(*arguments).first,
                     detail::fresh_histories(*m_context, entry),
                     std::optional<CallStackView>());
    }

    /// Continue from an interned program state of this task and program.
    StoredState start_state(ProgramStateView<Kind> state) { return store(planning_state(state), state.module_state(), call_stack(state)); }

    /// The program state interned: its builder's children through the repositories that hold them (its planning
    /// state registered in the state repository, its registers in the denotation repository), then itself.
    ProgramStateView<Kind> materialize(ProgramStateBuilderView<Kind> state)
    { return m_context->execution_repository->insert(state, m_context->execution_builder).first; }

    /// The caller's frame, interned: its activation, returning to `return_state`, the call rule and its effect features'
    /// values at the call, and its own caller.
    CallStackView save_caller(ProgramStateBuilderView<Kind> state, MemoryStateView return_state, RuleView<CallTag> rule, runir::kr::description_logic::semantics::CallArgumentsView values)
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

    /// An activation of these parts, each as read, into `target`: a builder of its own, its registers copied into
    /// theirs, its other parts interned (urd::copy_child).
    template<urd::ReadsAs<Module> M,
             urd::ReadsAs<policy::MemoryState> Memory,
             urd::ReadsAs<runir::kr::description_logic::semantics::RegisterValues> R,
             urd::ReadsAs<runir::kr::description_logic::semantics::CallArguments> A>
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
        urd::visit_view(registers, [&](const auto& values) { runir::kr::description_logic::semantics::assign(urd::builder_of(activation.registers, m_registers), values); });
        urd::copy_child(activation.arguments, arguments);
        urd::copy_child(activation.histories, histories);
    }
};

#ifndef RUNIR_HEADER_INSTANTIATION

extern template class InternedExecutionStorage<tyr::GroundTag>;
extern template class InternedExecutionStorage<tyr::LiftedTag>;
extern template class TransientExecutionStorage<tyr::GroundTag>;
extern template class TransientExecutionStorage<tyr::LiftedTag>;

#endif

}  // namespace runir::kr::policy

#endif
