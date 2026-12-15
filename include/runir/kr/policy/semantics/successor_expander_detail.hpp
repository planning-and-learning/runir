// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_SUCCESSOR_EXPANDER_DETAIL_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_SUCCESSOR_EXPANDER_DETAIL_HPP_

#include "runir/datasets/state_graph.hpp"
#include "runir/kr/declarations.hpp"
#include "runir/kr/dl/semantics/object_rows.hpp"
#include "runir/kr/dl/semantics/denotation_view.hpp"
#include "runir/kr/dl/semantics/interning.hpp"
#include "runir/kr/dl/semantics/register_values_view_concepts.hpp"
#include "runir/kr/policy/semantics/compatibility.hpp"
#include "runir/kr/features/dl/semantics/evaluation.hpp"
#include "runir/kr/policy/semantics/evaluation_environment.hpp"
#include "runir/kr/policy/semantics/execution_storage.hpp"
#include "runir/kr/policy/semantics/execution_storage_detail.hpp"
#include "runir/kr/policy/semantics/execution_view.hpp"
#include "runir/kr/policy/semantics/labeled_node.hpp"
#include "runir/kr/policy/semantics/program_executor_data.hpp"
#include "runir/kr/policy/semantics/program_step.hpp"
#include "runir/kr/policy/syntax/program_view.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/policy/semantics/rule_evaluator_concepts.hpp"
#include "runir/kr/policy/syntax/rule_variant_view.hpp"
#include "runir/kr/policy/syntax/rule_view.hpp"
#include "runir/kr/policy/syntax/xcondition_view.hpp"
#include "runir/kr/policy/syntax/xeffect_view.hpp"
#include "runir/kr/task_context.hpp"
#include "tyr/formalism/planning/environment_actions.hpp"

#include <algorithm>
#include <boost/mp11.hpp>
#include <concepts>
#include <cstddef>
#include <functional>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <tyr/formalism/planning/action_view.hpp>
#include <tyr/formalism/repository.hpp>
#include <tyr/planning/environments/deterministic/successors/successor_view.hpp>
#include <tyr/planning/nodes/node_view.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/successors/successor_generator.hpp>
#include <tyr/planning/tasks/ground/task.hpp>
#include <tyr/planning/tasks/lifted/task.hpp>
#include <urd/bits.hpp>
#include <urd/config.hpp>
#include <urd/repr/maps/index_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/slots/slots.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>
#include <yggdrasil/core/config.hpp>

namespace runir::kr::policy::detail
{

template<tyr::TaskKind Kind, ExecutionStorageConcept<Kind> Storage>
policy::ProgramStep<Kind, StorageStoredState<Storage>>
make_step(policy::ProgramOutcome status, StorageStoredState<Storage> state, const runir::kr::TaskContextPtr<Kind>& task_context)
{ return policy::ProgramStep<Kind, StorageStoredState<Storage>>(status, std::move(state), task_context); }

template<tyr::TaskKind Kind, ExecutionStorageConcept<Kind> Storage>
policy::ProgramStep<Kind, StorageStoredState<Storage>>
applied(StorageStoredState<Storage> state, RuleVariantView rule, const runir::kr::TaskContextPtr<Kind>& task_context)
{
    auto step = make_step<Kind, Storage>(policy::ProgramOutcome::APPLIED, std::move(state), task_context);
    step.rule = rule;
    return step;
}

/// The step of `rule` to a planning successor, unless its module's histories reject it (a concept rule's also requires
/// progress: next_histories).
template<tyr::TaskKind Kind,
         ExecutionStorageConcept<Kind> Storage,
         tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
         runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
         urd::ViewOf<ProgramState<Kind>> S,
         typename PlanningNode>
auto planning_step(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                   S state,
                   const policy::LabeledNode<Kind, PlanningNode>& successor,
                   RuleVariantView rule,
                   MemoryStateView memory_state)
{
    using Step = policy::ProgramStep<Kind, StorageStoredState<Storage>>;
    const auto& task_context = *context.task_context;
    const auto histories = context.planning_histories(state, successor, std::holds_alternative<RuleView<CruleTag>>(rule.variant()));
    if (!histories)
        return std::optional<Step>();
    auto target = urd::visit_view(state.module_state(),
                                  [&](const auto& module_)
                                  {
                                      return context.storage->store(successor.node().state().unpack(),
                                                                    module_.mod(),
                                                                    memory_state,
                                                                    module_.registers(),
                                                                    module_.arguments(),
                                                                    *histories,
                                                                    call_stack(state));
                                  });
    auto step = applied<Kind, Storage>(std::move(target), rule, task_context);
    if constexpr (policy::PackableSuccessor<policy::LabeledNode<Kind, PlanningNode>, tyr::planning::StateRepository<Kind>>)
        step.planning_successor = successor.pack(*task_context->search_context->state_repository);
    step.state_transition = urd::data<datasets::StateGraphEdgeLabel> { successor.label(), static_cast<ygg::float_t>(1) };
    return std::optional<Step>(std::move(step));
}

/// Retains candidate bindings while child evaluations clear their denotation caches.
/// The expander owns the binding pool and must outlive the choice in every memorization mode.
template<runir::kr::dl::CategoryTag Category>
struct Choice
{
private:
    urd::unique_slot_ptr<runir::kr::dl::semantics::DenotationElementViewList<Category>> m_bindings;
    RuleVariantView m_rule;
    size_t m_position = 0;

public:
    template<typename Denotation>
        requires std::ranges::input_range<Denotation>
                     && std::same_as<std::ranges::range_value_t<Denotation>, runir::kr::dl::semantics::DenotationElementView<Category>>
    Choice(RuleVariantView rule_, Denotation denotation, urd::Store<urd::slots<runir::kr::dl::semantics::DenotationElementViewList<Category>>>& pool) :
        m_bindings(pool.make_unique()),
        m_rule(rule_)
    {
        m_bindings->clear();
        for (const auto binding : denotation)
            m_bindings->push_back(binding);
    }

    [[nodiscard]] RuleVariantView rule() const noexcept { return m_rule; }

    runir::kr::dl::semantics::DenotationElementViewList<Category>& bindings() noexcept { return *m_bindings; }

    [[nodiscard]] const runir::kr::dl::semantics::DenotationElementViewList<Category>& bindings() const noexcept { return *m_bindings; }

    [[nodiscard]] bool exhausted() const noexcept { return m_position == bindings().size(); }

    [[nodiscard]] const auto& current() const { return bindings().at(m_position); }

    void advance() noexcept { ++m_position; }

    [[nodiscard]] bool has_alternatives() const noexcept { return bindings().size() > 1; }

    [[nodiscard]] size_t count() const noexcept { return bindings().size(); }
};

}  // namespace runir::kr::policy::detail

namespace runir::kr::policy::detail
{

struct DoRuleWorkspace;
struct ChooseRuleWorkspace;

}  // namespace runir::kr::policy::detail

namespace runir::kr::policy
{

/// Borrows execution services and retains one prepared planning-state view for the evaluation.
/// Rule evaluators never own or refer back to an expander.
template<tyr::TaskKind Kind,
         policy::ExecutionStorageConcept<Kind> Storage,
         tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
         runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy>
struct RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>
{
    const runir::kr::TaskContextPtr<Kind>* task_context;
    Storage* storage;
    policy::EvaluationEnvironment<Kind, EvaluationPolicy>* environment;
    policy::detail::DoRuleWorkspace* do_workspace;
    policy::detail::ChooseRuleWorkspace* choose_workspace;
    PlanningState planning_state;

    template<urd::ViewOf<policy::ProgramState<Kind>> State>
    auto make_state_context(State state)
    {
        environment->select_source(state);
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_) { return environment->make_state_context(planning_state, module_.arguments(), module_.registers()); });
    }

    /// From this context's planning state to a candidate's (its storage's successor: of another state type, where this
    /// one is registered and the storage builds its successors).
    template<urd::ViewOf<policy::ProgramState<Kind>> State, typename Candidate, ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    auto make_transition_context(State state, const policy::LabeledNode<Kind, Candidate, Binding>& candidate)
    {
        environment->select_source(state);
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_)
                               {
                                   return environment->make_transition_context(planning_state,
                                                                                  candidate.node().state().unpack(),
                                                                                  module_.arguments(),
                                                                                  module_.registers(),
                                                                                  module_.registers());
                               });
    }

    /// The histories after `state`'s planning transition to `candidate` (policy::detail::next_histories), with
    /// `progress` required of the candidate's binding (a concept rule's).
    template<urd::ViewOf<policy::ProgramState<Kind>> State, typename Candidate, ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    std::optional<policy::HistoriesView> planning_histories(State state, const policy::LabeledNode<Kind, Candidate, Binding>& candidate, bool progress)
    {
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_) -> std::optional<policy::HistoriesView>
                               {
                                   const auto mod = urd::interned_view(module_.mod());
                                   const auto previous = urd::interned_view(module_.histories());
                                   if (!mod.indexical())
                                       return previous;
                                   environment->select_source(state);
                                   environment->reset_target();
                                   auto transition = environment->make_transition_context(planning_state,
                                                                                             candidate.node().state().unpack(),
                                                                                             module_.arguments(),
                                                                                             module_.registers(),
                                                                                             module_.registers());
                                   return policy::detail::next_histories(**task_context,
                                                                         mod,
                                                                         previous,
                                                                         transition,
                                                                         progress ? std::optional(candidate.label()) : std::optional<Binding>());
                               });
    }

    /// The histories after `state`'s registers become `target_registers` (a load's or a choice's binding), its planning
    /// state the same (policy::detail::next_histories).
    template<urd::ViewOf<policy::ProgramState<Kind>> State, urd::ReadsAs<runir::kr::dl::semantics::RegisterValues> R>
    std::optional<policy::HistoriesView> binding_histories(State state, const R& target_registers)
    {
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_) -> std::optional<policy::HistoriesView>
                               {
                                   const auto mod = urd::interned_view(module_.mod());
                                   const auto previous = urd::interned_view(module_.histories());
                                   if (!mod.indexical())
                                       return previous;
                                   environment->select_source(state);
                                   environment->reset_target();
                                   auto transition = environment->make_transition_context(planning_state,
                                                                                             planning_state,
                                                                                             module_.arguments(),
                                                                                             module_.registers(),
                                                                                             target_registers);
                                   return policy::detail::next_histories(**task_context,
                                                                         mod,
                                                                         previous,
                                                                         transition,
                                                                         std::optional<tyr::formalism::ActionRowView>());
                               });
    }
};

}  // namespace runir::kr::policy

namespace runir::kr::policy::detail
{

template<tyr::TaskKind Kind>
class ActionRuleEvaluator
{
    RuleView<ActionTag> m_rule;
    RuleVariantView m_variant;
    tyr::formalism::ActionVariantView<tyr::LiftedTag> m_action;
    // Retained scratch for decoding query rows; each use completes before any callback.
    /// The offered binding (the action and the row's objects), read through the planning repository when checked.
    /// The binding offered for the action, being filled: a row's builder.
    mutable urd::builder<ygg::Row<tyr::formalism::ActionVariant<tyr::LiftedTag>>, tyr::formalism::Repository> m_offer;
    mutable urd::Store<urd::sequence<ygg::Value>> m_row;

    static void require_applicable(tyr::planning::ActionBindingStatus status)
    {
        if (status == tyr::planning::ActionBindingStatus::OUTSIDE_PARAMETER_DOMAIN)
            throw std::logic_error("Action rule: object is outside the action parameter domain.");
        if (status != tyr::planning::ActionBindingStatus::APPLICABLE)
            throw std::logic_error("Action rule: offered action is not applicable.");
    }

public:
    using RuleTag = ActionTag;

    ActionRuleEvaluator(RuleView<ActionTag> rule, RuleVariantView variant, tyr::formalism::ActionVariantView<tyr::LiftedTag> action) :
        m_rule(rule),
        m_variant(variant),
        m_action(action)
    { m_offer.relation = action; }

    auto rule() const noexcept { return m_rule; }

    auto get_variant() const noexcept { return m_variant; }

private:
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate>
    bool
    effects_hold(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Candidate& candidate) const
    {
        context.environment->reset_target();
        auto transition = urd::visit_view(state.module_state(),
                                          [&](const auto& activation)
                                          {
                                              return context.environment->make_transition_context(context.planning_state,
                                                                                                     candidate.state().unpack(),
                                                                                                     activation.arguments(),
                                                                                                     activation.registers(),
                                                                                                     activation.registers());
                                          });
        return all_effects_hold<Kind>(m_rule.effects(), transition);
    }

public:
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             policy::EmitConcept<policy::ProgramStep<Kind, StorageStoredState<Storage>>> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool
    emit(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Emit& emit, const Stop& stop) const
    {
        const auto& planning_state = context.planning_state;
        const auto rule = m_rule;
        const auto rule_variant = m_variant;
        if (!policy::rule_is_applicable(rule, state, planning_state, *context.environment))
            return true;
        auto state_context = context.make_state_context(state);
        const auto query = evaluate<Kind>(rule.query_feature(), state_context);
        // Tyr reads a source from a node: one for every offer of this state. Policy applicability has no carried path metric.
        const auto planning_node = tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::node<Kind>(planning_state), &planning_state.context());
        auto& search = *(*context.task_context)->search_context;
        for (const auto row : query.rows())
        {
            if (stop())
                return false;
            m_offer.values.clear();
            ygg::with_values(row,
                             [this](const auto& values)
                             {
                                 for (const ygg::Value value : values)
                                     m_offer.values.push_back(value);
                             });
            const auto offer = urd::resolve(m_offer, *planning_state.context().task()->repository());
            const auto actions = search.successor_generator->applicable_actions(
                planning_node,
                tyr::planning::ActionBindingFilter<Kind> { .action = tyr::formalism::action_of(offer), .accept = {}, .stop = {} });
            require_applicable(search.successor_generator->check_action_binding(actions, offer));
            // An applicable ground offer names a ground action of the task, interned already; a lifted one is interned
            // through the context's scratch, so that a warm call allocates nothing.
            auto binding = std::optional<tyr::formalism::ActionRowView> {};
            if constexpr (std::same_as<Kind, tyr::GroundTag>)
                binding = search.task->repository()->find(offer, search.builder);
            else
                binding = search.task->repository()->insert(offer, search.builder).first;
            URD_ASSUME(binding.has_value());
            const auto candidate = context.storage->successor(actions, *binding);
            // Effects filter the offered transitions, as for Do rules.
            if (!effects_hold(context, state, candidate))
                continue;
            const auto labeled = policy::LabeledNode<Kind, typename Storage::PlanningNode> { *binding, candidate };
            auto step = detail::planning_step(context, state, labeled, rule_variant, rule.target());
            if (step && !emit(std::move(*step)))
                return false;
        }
        return true;
    }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool matches(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                 State state,
                 const tyr::planning::ApplicableActions<Kind>& actions,
                 const policy::LabeledNode<Kind, Candidate, Binding>& candidate) const
    {
        const auto& planning_state = context.planning_state;
        const auto rule = m_rule;
        const auto action = candidate.label().relation();
        if (!policy::rule_is_applicable(rule, state, planning_state, *context.environment) || !urd::is_interned_as(action, m_action))
            return false;
        auto state_context = context.make_state_context(state);
        const auto query = evaluate<Kind>(rule.query_feature(), state_context);
        const auto& label = candidate.label();
        if (label.values().size() != query.columns().size()
            || !query.contains(runir::kr::dl::encode_object_row(label.values(), m_row)))  // object columns: canonical values
            return false;
        const auto& search = *(*context.task_context)->search_context;
        const auto status = search.successor_generator->check_action_binding(actions, candidate.label());
        require_applicable(status);
        return effects_hold(context, state, candidate.node());
    }
};

}  // namespace runir::kr::policy::detail

namespace runir::kr::policy::detail
{

template<tyr::TaskKind Kind>
class BacktrackRuleEvaluator
{
    RuleView<BacktrackTag> m_rule;
    RuleVariantView m_variant;

public:
    using RuleTag = BacktrackTag;

    BacktrackRuleEvaluator(RuleView<BacktrackTag> rule, RuleVariantView variant) : m_rule(rule), m_variant(variant) {}

    [[nodiscard]] auto rule() const noexcept { return m_rule; }

    [[nodiscard]] auto get_variant() const noexcept { return m_variant; }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             policy::EmitConcept<policy::ProgramStep<Kind, StorageStoredState<Storage>>> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool
    emit(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Emit& emit, const Stop& stop) const
    {
        if (!policy::rule_is_applicable(m_rule, state, context.planning_state, *context.environment))
            return true;
        if (stop())
            return false;
        auto failure = detail::make_step<Kind, Storage>(policy::ProgramOutcome::FAILURE, context.storage->retain(state), *context.task_context);
        failure.rule = m_variant;
        return emit(std::move(failure));
    }
};

}  // namespace runir::kr::policy::detail

namespace runir::kr::policy::detail
{

template<tyr::TaskKind Kind>
class CallRuleEvaluator
{
    RuleView<CallTag> m_rule;
    RuleVariantView m_variant;
    std::optional<ModuleView> m_callee;

public:
    using RuleTag = CallTag;

    CallRuleEvaluator(RuleView<CallTag> rule, RuleVariantView variant, ProgramView program) :
        m_rule(rule),
        m_variant(variant),
        m_callee(program.find_module(rule.callee()))
    {
    }

    [[nodiscard]] auto rule() const noexcept { return m_rule; }

    [[nodiscard]] auto get_variant() const noexcept { return m_variant; }

private:
    static bool arguments_match(ModuleView callee, runir::kr::dl::semantics::CallArgumentsView arguments)
    {
        return arguments.template arguments<runir::kr::dl::ConceptTag>().size() == callee.template arguments<runir::kr::dl::ConceptTag>().size()
               && arguments.template arguments<runir::kr::dl::RoleTag>().size() == callee.template arguments<runir::kr::dl::RoleTag>().size()
               && arguments.template arguments<runir::kr::dl::BooleanTag>().size() == callee.template arguments<runir::kr::dl::BooleanTag>().size()
               && arguments.template arguments<runir::kr::dl::NumericalTag>().size() == callee.template arguments<runir::kr::dl::NumericalTag>().size();
    }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    auto evaluate_call_arguments(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                                 RuleView<CallTag> rule,
                                 State state,
                                 const PlanningState& planning_state) const
    {
        auto result = (*context.task_context)->dl_builder.template scratch<runir::kr::dl::semantics::CallArguments>();
        auto state_context = urd::visit_view(state.module_state(),
                                             [&](const auto& module_)
                                             { return context.environment->make_call_context(planning_state, module_.arguments(), module_.registers()); });
        for (const auto& argument : rule.arguments())
            std::visit(
                [&]<typename FeatureTag, typename FC>(urd::index_view<runir::kr::features::Feature<FeatureTag>, FC> feature)
                {
                    const auto denotation = evaluate<Kind>(std::visit([](auto concrete) { return concrete.feature(); }, feature.variant()), state_context);
                    if constexpr (std::same_as<FeatureTag, runir::kr::dl::ConceptTag>)
                        result->concept_arguments.push_back(denotation.index());
                    else if constexpr (std::same_as<FeatureTag, runir::kr::dl::RoleTag>)
                        result->role_arguments.push_back(denotation.index());
                    else if constexpr (std::same_as<FeatureTag, runir::kr::dl::BooleanTag>)
                        result->boolean_arguments.push_back(denotation.index());
                    else
                        result->numerical_arguments.push_back(denotation.index());
                },
                argument);
        return (*context.task_context)->dl_denotation_repository->insert(*result).first;
    }

    /// The values of the rule's effect features at the call (its Boolean and its numerical effects, each in effect
    /// order), in the caller's context: the return checks the effects against them.
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    auto evaluate_call_values(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                              RuleView<CallTag> rule,
                              State state,
                              const PlanningState& planning_state) const
    {
        auto result = (*context.task_context)->dl_builder.template scratch<runir::kr::dl::semantics::CallArguments>();
        auto state_context = urd::visit_view(state.module_state(),
                                             [&](const auto& module_)
                                             { return context.environment->make_call_context(planning_state, module_.arguments(), module_.registers()); });
        for (const auto effect : rule.effects())
            std::visit(
                [&]<runir::kr::features::FeatureTag FeatureTag, typename ObservationTag, typename EC>(
                    urd::index_view<runir::kr::policy::ConcreteEffect<FeatureTag, ObservationTag>, EC> concrete)
                {
                    const auto denotation = runir::kr::features::evaluate<Kind>(concrete.feature(), state_context);
                    if constexpr (std::same_as<FeatureTag, runir::kr::dl::BooleanTag>)
                        result->boolean_arguments.push_back(denotation.index());
                    else
                        result->numerical_arguments.push_back(denotation.index());
                },
                effect);
        return (*context.task_context)->dl_denotation_repository->insert(*result).first;
    }

public:
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             policy::EmitConcept<policy::ProgramStep<Kind, StorageStoredState<Storage>>> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool
    emit(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Emit& emit, const Stop& stop) const
    {
        const auto& planning_state = context.planning_state;
        const auto rule = m_rule;
        const auto rule_variant = m_variant;
        if (!policy::rule_is_applicable(rule, state, planning_state, *context.environment))
            return true;
        auto arguments = evaluate_call_arguments(context, rule, state, planning_state);
        const auto callee = m_callee;
        if (stop())
            return false;
        if (!callee || !arguments_match(*callee, arguments))
            return emit(detail::make_step<Kind, Storage>(policy::ProgramOutcome::MALFORMED_CALL, context.storage->retain(state), *context.task_context));

        const auto values = evaluate_call_values(context, rule, state, planning_state);
        auto caller = context.storage->save_caller(state, rule.target(), rule, values);
        auto registers = (*context.task_context)->dl_builder.template scratch<runir::kr::dl::semantics::RegisterValues>();
        registers->concept_values.resize(callee->template registers<runir::kr::dl::ConceptTag>().size());
        registers->role_values.resize(callee->template registers<runir::kr::dl::RoleTag>().size());
        auto target = context.storage->store(planning_state,
                                             *callee,
                                             callee->entry_memory_state(),
                                             context.storage->registers(*registers),
                                             arguments,
                                             detail::fresh_histories(**context.task_context, *callee),
                                             std::optional(caller));
        return emit(detail::applied<Kind, Storage>(std::move(target), rule_variant, *context.task_context));
    }
};

}  // namespace runir::kr::policy::detail

namespace runir::kr::policy::detail
{

/// Load and Choose bind one register using caller-owned scratch.
template<tyr::TaskKind Kind, BindingRuleKind Tag, urd::ReadsAs<runir::kr::dl::semantics::RegisterValues> R, ExecutionStorageConcept<Kind> Storage>
auto bound_registers(RuleView<Tag> rule,
                     const R& source,
                     const runir::kr::dl::semantics::DenotationElementView<typename Tag::Category>& value,
                     urd::data<runir::kr::dl::semantics::RegisterValues>& registers,
                     Storage& storage)
{
    urd::visit_view(source, [&registers](const auto& values) { runir::kr::dl::semantics::assign(registers, values); });
    runir::kr::dl::semantics::assign_register(registers, rule.slot().identifier(), value);
    return storage.registers(registers);
}

template<tyr::TaskKind Kind,
         BindingRuleKind Tag,
         urd::ViewOf<ProgramState<Kind>> S,
         tyr::planning::StateBuilderViewConcept<Kind> PS,
         urd::ReadsAs<runir::kr::dl::semantics::RegisterValues> R,
         runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy>
bool binding_effects_match(RuleView<Tag> rule,
                           S state,
                           const PS& planning_state,
                           const R& registers,
                           EvaluationEnvironment<Kind, EvaluationPolicy>& environment)
{
    if (rule.effects().empty())
        return true;
    environment.reset_target();
    return urd::visit_view(state.module_state(),
                           [&](const auto& module_)
                           {
                               auto transition =
                                   environment.make_transition_context(planning_state, planning_state, module_.arguments(), module_.registers(), registers);
                               return is_compatible_with<Kind>(rule, transition);
                           });
}

}  // namespace runir::kr::policy::detail

namespace runir::kr::policy::detail
{

struct ChooseRuleWorkspace
{
    urd::Store<urd::slots<runir::kr::dl::semantics::DenotationElementViewList<runir::kr::dl::ConceptTag>>> concept_bindings;
    urd::Store<urd::slots<runir::kr::dl::semantics::DenotationElementViewList<runir::kr::dl::RoleTag>>> role_bindings;
    urd::Store<urd::sequence<ygg::uint_t>> order_scores;
    urd::Store<urd::sequence<size_t>> order_indices;
};

template<tyr::TaskKind Kind, runir::kr::dl::ConceptOrRoleTag Category>
class ChooseRuleEvaluator
{
    RuleView<ChooseTag<Category>> m_rule;
    RuleVariantView m_variant;

public:
    using RuleTag = ChooseTag<Category>;

    ChooseRuleEvaluator(RuleView<ChooseTag<Category>> rule, RuleVariantView variant) : m_rule(rule), m_variant(variant) {}

    [[nodiscard]] auto rule() const noexcept { return m_rule; }

    [[nodiscard]] auto get_variant() const noexcept { return m_variant; }

    /// Resume a retained choice after child search; emit() only enumerates and prepares its alternatives.
    /// Bind a register and move memory while preserving the planning state and caller stack.
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    auto
    choice_step(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Choice<Category>& choice) const
    {
        if (choice.exhausted())
        {
            auto failure = detail::make_step<Kind, Storage>(policy::ProgramOutcome::FAILURE, context.storage->retain(state), *context.task_context);
            failure.rule = choice.rule();
            return failure;
        }
        const auto rule = m_rule;
        auto registers = (*context.task_context)->dl_builder.template scratch<runir::kr::dl::semantics::RegisterValues>();
        const auto target_registers =
            urd::visit_view(state.module_state(),
                            [&](const auto& module_) { return bound_registers<Kind>(rule, module_.registers(), choice.current(), *registers, *context.storage); });
        // Its alternatives were admitted as they were chosen from (emit_choice).
        const auto histories = context.binding_histories(state, target_registers);
        if (!histories)
            throw std::logic_error("Choice: an admitted alternative's histories reject it.");
        auto target = urd::visit_view(state.module_state(),
                                      [&](const auto& module_)
                                      {
                                          return context.storage->store(context.planning_state,
                                                                        module_.mod(),
                                                                        rule.target(),
                                                                        target_registers,
                                                                        module_.arguments(),
                                                                        *histories,
                                                                        call_stack(state));
                                      });
        return detail::applied<Kind, Storage>(std::move(target), choice.rule(), *context.task_context);
    }

private:
    template<typename Denotation>
        requires std::ranges::input_range<Denotation>
                 && std::same_as<std::ranges::range_value_t<Denotation>, runir::kr::dl::semantics::DenotationElementView<Category>>
    auto make_choice(ChooseRuleWorkspace& workspace, RuleVariantView rule, Denotation denotation) const
    {
        if constexpr (std::same_as<Category, runir::kr::dl::ConceptTag>)
            return detail::Choice<Category>(rule, denotation, workspace.concept_bindings);
        else
            return detail::Choice<Category>(rule, denotation, workspace.role_bindings);
    }

    /// Ordering is evaluated after binding, and only rearranges the admitted values.
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             policy::EmitConcept<Choice<Category>> Emit,
             policy::StopConcept Stop,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Denotation>
        requires std::ranges::input_range<Denotation>
                 && std::same_as<std::ranges::range_value_t<Denotation>, runir::kr::dl::semantics::DenotationElementView<Category>>
    bool emit_choice(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                     ChooseRuleWorkspace& workspace,
                     RuleView<ChooseTag<Category>> rule,
                     RuleVariantView rule_variant,
                     State state,
                     const PlanningState& planning_state,
                     Denotation denotation,
                     const Emit& emit,
                     const Stop& stop) const
    {
        auto choice = make_choice(workspace, rule_variant, denotation);
        if (stop())
            return false;
        // Its alternatives are those its effects and its module's histories admit (next_histories).
        const auto indexical = urd::visit_view(state.module_state(), [](const auto& module_) { return urd::interned_view(module_.mod()).indexical(); });
        if (!rule.effects().empty() || indexical)
        {
            auto registers = (*context.task_context)->dl_builder.template scratch<runir::kr::dl::semantics::RegisterValues>();
            auto& bindings = choice.bindings();
            auto admitted = bindings.begin();
            for (const auto& value : bindings)
            {
                if (stop())
                    return false;
                const auto target_registers =
                    urd::visit_view(state.module_state(),
                                    [&](const auto& module_) { return bound_registers<Kind>(rule, module_.registers(), value, *registers, *context.storage); });
                if (binding_effects_match(rule, state, planning_state, target_registers, *context.environment)
                    && context.binding_histories(state, target_registers))
                    *admitted++ = value;
            }
            bindings.erase(admitted, bindings.end());
            if (stop())
                return false;
        }
        if (rule.order().empty() || !choice.has_alternatives())
            return emit(std::move(choice));

        // Flat scratch buffers are reused across choices; only ordered values survive in the DFS frame.
        workspace.order_scores.clear();
        workspace.order_indices.clear();
        const auto width = rule.order().size();
        auto registers = (*context.task_context)->dl_builder.template scratch<runir::kr::dl::semantics::RegisterValues>();
        for (const auto& value : choice.bindings())
        {
            if (stop())
                return false;
            const auto target_registers = urd::visit_view(state.module_state(),
                                                          [&](const auto& activation)
                                                          { return bound_registers<Kind>(rule, activation.registers(), value, *registers, *context.storage); });
            context.environment->reset_target();
            auto transition = urd::visit_view(state.module_state(),
                                              [&](const auto& activation)
                                              {
                                                  return context.environment->make_transition_context(planning_state,
                                                                                                         planning_state,
                                                                                                         activation.arguments(),
                                                                                                         activation.registers(),
                                                                                                         target_registers);
                                              });
            for (auto term : rule.order())
            {
                if (stop())
                    return false;
                workspace.order_scores.push_back(
                    std::visit([&](auto feature) { return ygg::uint_t(evaluate<Kind>(feature, transition.target_context()).value()); }, term.feature()));
            }
            workspace.order_indices.push_back(workspace.order_indices.size());
        }
        if (stop())
            return false;
        // The original ordinal is the final key, giving stable ties without sort scratch allocations.
        std::sort(workspace.order_indices.begin(),
                  workspace.order_indices.end(),
                  [&](size_t lhs, size_t rhs)
                  {
                      size_t column = 0;
                      for (auto term : rule.order())
                      {
                          const auto left = workspace.order_scores[lhs * width + column];
                          const auto right = workspace.order_scores[rhs * width + column++];
                          if (left != right)
                              return term.direction() == OrderDirection::MIN ? left < right : left > right;
                      }
                      return lhs < rhs;
                  });
        if (stop())
            return false;
        // Convert the sorted source indices into an in-place permutation.
        for (size_t i = 0; i < workspace.order_indices.size(); ++i)
        {
            auto current = i;
            while (workspace.order_indices[current] != i)
            {
                const auto next = workspace.order_indices[current];
                std::swap(choice.bindings()[current], choice.bindings()[next]);
                workspace.order_indices[current] = current;
                current = next;
            }
            workspace.order_indices[current] = current;
        }
        return !stop() && emit(std::move(choice));
    }

public:
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             policy::EmitConcept<Choice<Category>> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool
    emit(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Emit& emit, const Stop& stop) const
    {
        const auto& planning_state = context.planning_state;
        auto& workspace = *context.choose_workspace;
        const auto rule = m_rule;
        const auto rule_variant = m_variant;
        if (!policy::rule_is_applicable(rule, state, planning_state, *context.environment))
            return true;
        auto state_context = context.make_state_context(state);
        const auto denotation = evaluate<Kind>(rule.feature(), state_context);
        return emit_choice(context, workspace, rule, rule_variant, state, planning_state, denotation.views(), emit, stop);
    }
};

}  // namespace runir::kr::policy::detail

namespace runir::kr::policy::detail
{

/// A Control rule: a memory move without a planning step.
template<tyr::TaskKind Kind>
class ControlRuleEvaluator
{
    RuleView<ControlTag> m_rule;
    RuleVariantView m_variant;

public:
    using RuleTag = ControlTag;

    ControlRuleEvaluator(RuleView<ControlTag> rule, RuleVariantView variant) : m_rule(rule), m_variant(variant) {}

    [[nodiscard]] auto rule() const noexcept { return m_rule; }

    [[nodiscard]] auto get_variant() const noexcept { return m_variant; }

    /// Emit its memory move where its conditions hold: the same planning state, registers and arguments.
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             policy::EmitConcept<policy::ProgramStep<Kind, StorageStoredState<Storage>>> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool
    emit(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Emit& emit, const Stop& stop) const
    {
        if (!policy::rule_is_applicable(m_rule, state, context.planning_state, *context.environment))
            return true;
        if (stop())
            return false;
        auto target = urd::visit_view(state.module_state(),
                                      [&](const auto& activation)
                                      {
                                          return context.storage->store(context.planning_state,
                                                                        activation.mod(),
                                                                        m_rule.target(),
                                                                        activation.registers(),
                                                                        activation.arguments(),
                                                                        urd::interned_view(activation.histories()),
                                                                        call_stack(state));
                                      });
        return emit(detail::applied<Kind, Storage>(std::move(target), m_variant, *context.task_context));
    }
};

}  // namespace runir::kr::policy::detail

namespace runir::kr::policy::detail
{

/// A concept rule (docs/concept-policies.rst): one planning transition by its action, its x-conditions holding of the
/// binding's objects in the source, its x-effects in the transition, its effects too; its module's histories admit it
/// only with progress (next_histories).
template<tyr::TaskKind Kind>
class CruleRuleEvaluator
{
    RuleView<CruleTag> m_rule;
    RuleVariantView m_variant;
    tyr::formalism::ActionVariantView<tyr::LiftedTag> m_action;

    /// The object a reference names: a binding's argument, or a concept register's (none while it is unbound).
    template<urd::ReadsAs<runir::kr::dl::semantics::RegisterValues> R, ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    static std::optional<ygg::uint_t> object(const auto& reference, const R& registers, Binding binding)
    {
        return std::visit(
            [&]<typename Reference>(const Reference& written) -> std::optional<ygg::uint_t>
            {
                if constexpr (std::same_as<Reference, ArgumentPosition>)
                    return static_cast<ygg::uint_t>(binding.value(written.value));  // an object column: the object's index
                else
                    return urd::visit_view(registers,
                                           [&](const auto& values) -> std::optional<ygg::uint_t>
                                           {
                                               const auto value = values.at(written.identifier());
                                               return value.has_value() ? std::optional(ygg::uint_t(value.value().index().value)) : std::nullopt;
                                           });
            },
            reference);
    }

    /// Whether its x-conditions hold of `binding` in `state`'s source context.
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool xconditions_hold(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, Binding binding) const
    {
        auto source = context.make_state_context(state);
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_)
                               {
                                   for (const auto condition : m_rule.xconditions())
                                   {
                                       const auto found = object(condition.object(), module_.registers(), binding);
                                       if (!found
                                           || evaluate<Kind>(condition.feature(), source).value().test(*found)
                                                  != (condition.operation() == ConditionOperation::BELONGS))
                                           return false;
                                   }
                                   return true;
                               });
    }

    /// Whether its x-effects and effects hold of the transition to `candidate`.
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool effects_hold(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                      State state,
                      const policy::LabeledNode<Kind, Candidate, Binding>& candidate) const
    {
        auto transition = context.make_transition_context(state, candidate);
        const auto xeffects_hold = urd::visit_view(state.module_state(),
                                                   [&](const auto& module_)
                                                   {
                                                       for (const auto effect : m_rule.xeffects())
                                                       {
                                                           const auto found = object(effect.object(), module_.registers(), candidate.label());
                                                           if (!found)
                                                               return false;
                                                           const auto before = evaluate<Kind>(effect.feature(), transition.source_context()).value().test(*found);
                                                           const auto after = evaluate<Kind>(effect.feature(), transition.target_context()).value().test(*found);
                                                           if (effect.operation() == EffectOperation::ENTER ? (before || !after) : (!before || after))
                                                               return false;
                                                       }
                                                       return true;
                                                   });
        return xeffects_hold && is_compatible_with<Kind>(m_rule, transition);
    }

public:
    using RuleTag = CruleTag;

    CruleRuleEvaluator(RuleView<CruleTag> rule, RuleVariantView variant, tyr::formalism::ActionVariantView<tyr::LiftedTag> action) :
        m_rule(rule),
        m_variant(variant),
        m_action(action)
    {
    }

    [[nodiscard]] auto rule() const noexcept { return m_rule; }

    [[nodiscard]] auto get_variant() const noexcept { return m_variant; }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             policy::EmitConcept<policy::ProgramStep<Kind, StorageStoredState<Storage>>> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool
    emit(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Emit& emit, const Stop& stop) const
    {
        const auto& planning_state = context.planning_state;
        if (!policy::rule_is_applicable(m_rule, state, planning_state, *context.environment))
            return true;
        auto& search = *(*context.task_context)->search_context;
        // Tyr reads a source from a node: one for every binding of this state.
        const auto planning_node = tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::node<Kind>(planning_state), &planning_state.context());
        const auto accept = [&](tyr::planning::ActionBindingView<Kind> binding) { return xconditions_hold(context, state, binding); };
        auto filter = tyr::planning::ActionBindingFilter<Kind> {};
        filter.action = m_action;
        // By reference: a std::function holds a reference inline, and so allocates nothing.
        filter.accept = std::ref(accept);
        filter.stop = std::ref(stop);
        // Each successor is generated from the enumeration's evaluation (a generator holds one at a time).
        const auto actions = search.successor_generator->applicable_actions(planning_node, filter);
        const auto visit = [&](tyr::planning::ActionBindingView<Kind> binding)
        {
            if (stop())
                return false;
            const auto candidate = context.storage->successor(actions, binding);
            context.environment->reset_target();
            const auto borrowed = policy::LabeledNode<Kind, typename Storage::PlanningNode, tyr::planning::ActionBindingView<Kind>> { binding, candidate };
            if (!effects_hold(context, state, borrowed))
                return true;
            if (stop())
                return false;
            const auto labeled =
                policy::LabeledNode<Kind, typename Storage::PlanningNode> { tyr::planning::intern(*search.task->repository(), binding, search.builder), candidate };
            auto step = detail::planning_step(context, state, labeled, m_variant, m_rule.target());
            return !step || emit(std::move(*step));
        };
        return search.successor_generator->for_each_applicable_action_binding(actions, std::ref(visit));
    }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool matches(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                 State state,
                 const policy::LabeledNode<Kind, Candidate, Binding>& candidate) const
    {
        if (!policy::rule_is_applicable(m_rule, state, context.planning_state, *context.environment))
            return false;
        if (!urd::is_interned_as(candidate.label().relation(), m_action))
            return false;
        return xconditions_hold(context, state, candidate.label()) && effects_hold(context, state, candidate);
    }
};

}  // namespace runir::kr::policy::detail

namespace runir::kr::policy::detail
{

struct DoRuleWorkspace
{
    urd::Store<urd::sequence<urd::bitset_span<const ygg::uint_t>>> denotations;
};

template<tyr::TaskKind Kind>
class DoRuleEvaluator
{
    RuleView<DoTag> m_rule;
    RuleVariantView m_variant;
    tyr::formalism::ActionVariantView<tyr::LiftedTag> m_action;

public:
    using RuleTag = DoTag;

    DoRuleEvaluator(RuleView<DoTag> rule, RuleVariantView variant, tyr::formalism::ActionVariantView<tyr::LiftedTag> action) :
        m_rule(rule),
        m_variant(variant),
        m_action(action)
    {
    }

    [[nodiscard]] auto rule() const noexcept { return m_rule; }

    [[nodiscard]] auto get_variant() const noexcept { return m_variant; }

private:
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    auto& evaluate_do_arguments(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                                DoRuleWorkspace& workspace,
                                RuleView<DoTag> rule,
                                State state) const
    {
        const auto arguments = rule.arguments();
        auto& denotations = workspace.denotations;
        denotations.clear();
        auto state_context = context.make_state_context(state);
        for (auto argument : arguments)
            denotations.push_back(evaluate<Kind>(argument, state_context).value());
        return denotations;
    }

    template<ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding, typename ConceptDenotations>
    static bool action_matches_do_arguments(RuleView<DoTag> rule, Binding action, const ConceptDenotations& denotations)
    {
        if (urd::visit_view(action.relation(), [](const auto& relation) { return relation.name(); }) != rule.action_name())
            return false;
        if (action.values().size() != denotations.size())
            return false;
        // The canonical values of its object columns are the objects' indices (a lifted binding may be borrowed, its pool not
        // yet made, so it is not read typed).
        for (size_t i = 0; i < denotations.size(); ++i)
            if (!denotations[i].test(static_cast<ygg::uint_t>(action.value(i))))
                return false;
        return true;
    }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate>
    bool do_effects_match(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                          RuleView<DoTag> rule,
                          State state,
                          const PlanningState& planning_state,
                          const Candidate& target_state) const
    {
        auto transition = urd::visit_view(state.module_state(),
                                          [&](const auto& activation)
                                          {
                                              return context.environment->make_transition_context(planning_state,
                                                                                                     target_state,
                                                                                                     activation.arguments(),
                                                                                                     activation.registers(),
                                                                                                     activation.registers());
                                          });
        return is_compatible_with<Kind>(rule, transition);
    }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool do_rule_matches(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                         DoRuleWorkspace& workspace,
                         RuleView<DoTag> rule,
                         State state,
                         const PlanningState& planning_state,
                         Binding action,
                         const Candidate& target_state) const
    {
        if (!policy::rule_is_applicable(rule, state, planning_state, *context.environment))
            return false;
        const auto& denotations = evaluate_do_arguments(context, workspace, rule, state);
        return action_matches_do_arguments(rule, action, denotations) && do_effects_match(context, rule, state, planning_state, target_state);
    }

public:
    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             policy::EmitConcept<policy::ProgramStep<Kind, StorageStoredState<Storage>>> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool
    emit(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Emit& emit, const Stop& stop) const
    {
        const auto& planning_state = context.planning_state;
        auto& workspace = *context.do_workspace;
        const auto rule = m_rule;
        const auto rule_variant = m_variant;
        if (!policy::rule_is_applicable(rule, state, planning_state, *context.environment))
            return true;
        const auto& denotations = evaluate_do_arguments(context, workspace, rule, state);
        if (std::ranges::any_of(denotations, [](const auto& denotation) { return denotation.count() == 0; }))
            return true;
        auto& search = *(*context.task_context)->search_context;
        // Tyr reads a source from a node: one for every binding of this state.
        const auto planning_node = tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::node<Kind>(planning_state), &planning_state.context());
        const auto accept = [&](tyr::planning::ActionBindingView<Kind> binding) { return action_matches_do_arguments(rule, binding, denotations); };
        auto filter = tyr::planning::ActionBindingFilter<Kind> {};
        filter.action = m_action;
        // By reference: a std::function holds a reference inline, and so allocates nothing.
        filter.accept = std::ref(accept);
        filter.stop = std::ref(stop);
        // Each successor is generated from the enumeration's evaluation (a generator holds one at a time).
        const auto actions = search.successor_generator->applicable_actions(planning_node, filter);
        const auto visit = [&](tyr::planning::ActionBindingView<Kind> binding)
        {
            if (stop())
                return false;
            const auto candidate = context.storage->successor(actions, binding);
            context.environment->reset_target();
            if (!do_effects_match(context, rule, state, planning_state, candidate.state().unpack()))
                return true;
            if (stop())
                return false;
            const auto labeled =
                policy::LabeledNode<Kind, typename Storage::PlanningNode> { tyr::planning::intern(*search.task->repository(), binding, search.builder), candidate };
            auto step = detail::planning_step(context, state, labeled, rule_variant, rule.target());
            return !step || emit(std::move(*step));
        };
        return search.successor_generator->for_each_applicable_action_binding(actions, std::ref(visit));
    }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool matches(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                 State state,
                 const policy::LabeledNode<Kind, Candidate, Binding>& candidate) const
    {
        const auto& planning_state = context.planning_state;
        return do_rule_matches(context, *context.do_workspace, m_rule, state, planning_state, candidate.label(), candidate.node().state().unpack());
    }
};

}  // namespace runir::kr::policy::detail

namespace runir::kr::policy::detail
{

template<tyr::TaskKind Kind, runir::kr::dl::ConceptOrRoleTag Category>
class LoadRuleEvaluator
{
    RuleView<LoadTag<Category>> m_rule;
    RuleVariantView m_variant;

public:
    using RuleTag = LoadTag<Category>;

    LoadRuleEvaluator(RuleView<LoadTag<Category>> rule, RuleVariantView variant) : m_rule(rule), m_variant(variant) {}

    [[nodiscard]] auto rule() const noexcept { return m_rule; }

    [[nodiscard]] auto get_variant() const noexcept { return m_variant; }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             policy::EmitConcept<policy::ProgramStep<Kind, StorageStoredState<Storage>>> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool
    emit(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Emit& emit, const Stop& stop) const
    {
        const auto& planning_state = context.planning_state;
        const auto rule = m_rule;
        const auto rule_variant = m_variant;
        if (!policy::rule_is_applicable(rule, state, planning_state, *context.environment))
            return true;
        auto state_context = context.make_state_context(state);
        const auto denotation = evaluate<Kind>(rule.feature(), state_context);
        auto registers = (*context.task_context)->dl_builder.template scratch<runir::kr::dl::semantics::RegisterValues>();
        for (const auto value : denotation.views())
        {
            if (stop())
                return false;
            const auto target_registers = urd::visit_view(state.module_state(),
                                                          [&](const auto& activation)
                                                          { return bound_registers<Kind>(rule, activation.registers(), value, *registers, *context.storage); });
            if (!binding_effects_match(rule, state, planning_state, target_registers, *context.environment))
                continue;
            const auto histories = context.binding_histories(state, target_registers);
            if (!histories)
                continue;
            auto target = urd::visit_view(state.module_state(),
                                          [&](const auto& activation)
                                          {
                                              return context.storage->store(planning_state,
                                                                            activation.mod(),
                                                                            rule.target(),
                                                                            target_registers,
                                                                            activation.arguments(),
                                                                            *histories,
                                                                            call_stack(state));
                                          });
            if (!emit(detail::applied<Kind, Storage>(std::move(target), rule_variant, *context.task_context)))
                return false;
        }
        return true;
    }
};

}  // namespace runir::kr::policy::detail

namespace runir::kr::policy::detail
{

/// A Policy rule: matched on the planning successors of the shared batch (one transition each).
template<tyr::TaskKind Kind>
class PolicyRuleEvaluator
{
    RuleView<PolicyTag> m_rule;
    RuleVariantView m_variant;

public:
    using RuleTag = PolicyTag;

    PolicyRuleEvaluator(RuleView<PolicyTag> rule, RuleVariantView variant) : m_rule(rule), m_variant(variant) {}

    [[nodiscard]] auto rule() const noexcept { return m_rule; }

    [[nodiscard]] auto get_variant() const noexcept { return m_variant; }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool matches(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                 State state,
                 const policy::LabeledNode<Kind, Candidate, Binding>& candidate) const
    {
        if (!policy::has_current_source<Kind>(m_rule, state))
            return false;
        auto transition = context.make_transition_context(state, candidate);
        return is_compatible_with<Kind>(m_rule, transition);
    }
};

}  // namespace runir::kr::policy::detail

namespace runir::kr::policy::detail
{

/// Prepared rule instances and reusable scratch for one task/program pair.
/// Records stay in place after construction; pending Choices borrow this owner's pools.
template<tyr::TaskKind Kind, runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy = runir::kr::dl::semantics::DeltaEvaluationPolicy<Kind>>
class RuleEvaluators
{
    using Concept = runir::kr::dl::ConceptTag;
    using Role = runir::kr::dl::RoleTag;
    using EvaluatorTypes = boost::mp11::mp_list<LoadRuleEvaluator<Kind, Concept>,
                                                LoadRuleEvaluator<Kind, Role>,
                                                PolicyRuleEvaluator<Kind>,
                                                ControlRuleEvaluator<Kind>,
                                                DoRuleEvaluator<Kind>,
                                                CallRuleEvaluator<Kind>,
                                                ChooseRuleEvaluator<Kind, Concept>,
                                                ChooseRuleEvaluator<Kind, Role>,
                                                ActionRuleEvaluator<Kind>,
                                                BacktrackRuleEvaluator<Kind>,
                                                CruleRuleEvaluator<Kind>>;
    using Evaluator = boost::mp11::mp_apply<std::variant, EvaluatorTypes>;
    runir::kr::TaskContextPtr<Kind> m_task_context;
    ProgramView m_program;
    EvaluationEnvironment<Kind, EvaluationPolicy> m_environment;
    urd::Store<urd::sequence<Evaluator>> m_rules;
    /// Where in m_rules the evaluator of a rule of the program is.
    urd::Store<urd::map<urd::index<policy::RuleVariant>, std::size_t>, urd::dense> m_rule_positions;
    ChooseRuleWorkspace m_choose;
    DoRuleWorkspace m_do;
    urd::Store<urd::sequence<PolicyRuleEvaluator<Kind>>> m_policy_rules;

    template<RuleKind Tag>
    auto prepare(RuleView<Tag> rule, RuleVariantView variant)
    {
        if constexpr (std::same_as<Tag, ActionTag> || std::same_as<Tag, DoTag> || std::same_as<Tag, CruleTag>)
        {
            for (const auto action : m_task_context->search_context->task->task().domain().actions())
                if (action.name().str() == rule.action_name())
                {
                    if constexpr (std::same_as<Tag, ActionTag>)
                        return ActionRuleEvaluator<Kind>(rule, variant, action);
                    else if constexpr (std::same_as<Tag, DoTag>)
                        return DoRuleEvaluator<Kind>(rule, variant, action);
                    else
                        return CruleRuleEvaluator<Kind>(rule, variant, action);
                }
            if constexpr (std::same_as<Tag, ActionTag>)
                throw std::logic_error("Action rule: action schema does not exist in the domain.");
            else if constexpr (std::same_as<Tag, DoTag>)
                throw std::logic_error("Do rule: action schema does not exist in the domain.");
            else
                throw std::logic_error("Concept rule: action schema does not exist in the domain.");
        }
        else if constexpr (std::same_as<Tag, CallTag>)
            return CallRuleEvaluator<Kind>(rule, variant, m_program);
        else if constexpr (std::same_as<Tag, PolicyTag>)
            return PolicyRuleEvaluator<Kind>(rule, variant);
        else if constexpr (std::same_as<Tag, ControlTag>)
            return ControlRuleEvaluator<Kind>(rule, variant);
        else if constexpr (std::same_as<Tag, BacktrackTag>)
            return BacktrackRuleEvaluator<Kind>(rule, variant);
        else if constexpr (ChooseRuleView<RuleView<Tag>>)
            return ChooseRuleEvaluator<Kind, RuleCategoryFor<Tag>>(rule, variant);
        else
            return LoadRuleEvaluator<Kind, RuleCategoryFor<Tag>>(rule, variant);
    }

    /// The rules of a state's module from its memory state (each interned: urd::interned_view).
    template<urd::ViewOf<ProgramState<Kind>> S>
    [[nodiscard]] auto source_rules(S state) const
    {
        return urd::visit_view(state.module_state(),
                               [this](const auto& module_state)
                               { return this->source_rules(urd::interned_view(module_state.mod()), urd::interned_view(module_state.memory_state())); });
    }

    [[nodiscard]] auto source_rules(ModuleView module_, MemoryStateView memory_state) const
    {
        const auto modules = m_program.modules();
        const auto belongs_to_program = &module_.context() == &m_program.context() && std::ranges::find(modules, module_) != modules.end();
        return module_.memory_transitions() | std::views::join
               | std::views::filter(
                   [belongs_to_program, memory_state](RuleVariantView rule)
                   { return belongs_to_program && std::visit([memory_state](auto concrete) { return concrete.source() == memory_state; }, rule.variant()); });
    }

    auto find_rule(RuleVariantView rule)
    {
        // Repository indices alone do not identify a rule supplied to apply().
        if (&rule.context() != &m_program.context())
            return m_rules.end();
        const auto found = m_rule_positions.find(rule.index());
        return found == m_rule_positions.end() ? m_rules.end() : m_rules.begin() + found->second;
    }

    template<typename Function>
        requires boost::mp11::mp_all_of_q<EvaluatorTypes, boost::mp11::mp_bind_front<std::is_invocable, Function>>::value
    decltype(auto) with_rule(RuleVariantView rule, Function function)
    {
        if (const auto found = find_rule(rule); found != m_rules.end())
            return std::visit(function, std::as_const(*found));
        // Direct application historically accepts rules outside the prepared program.
        return std::visit(
            [&](auto concrete) -> decltype(auto)
            {
                const auto evaluator = prepare(concrete, rule);
                return function(evaluator);
            },
            rule.variant());
    }

    /// Whether `evaluator`'s rule matches `candidate`, generated with `actions` (the applicable actions of the planning
    /// node, an action rule checks the candidate's binding with).
    template<typename Evaluator,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool matches(const Evaluator& evaluator,
                 policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                 State state,
                 const tyr::planning::ApplicableActions<Kind>& actions,
                 const policy::LabeledNode<Kind, Candidate, Binding>& candidate)
    {
        using Tag = typename Evaluator::RuleTag;
        if constexpr (std::same_as<Tag, ActionTag>)
            return evaluator.matches(context, state, actions, candidate);
        else if constexpr (std::same_as<Tag, DoTag> || std::same_as<Tag, PolicyTag> || std::same_as<Tag, CruleTag>)
            return evaluator.matches(context, state, candidate);
        else
            return false;
    }

public:
    RuleEvaluators(runir::kr::TaskContextPtr<Kind> task_context, ProgramView program) :
        m_task_context(task_context ? std::move(task_context) : throw std::invalid_argument("RuleEvaluators requires a task context.")),
        m_program(program),
        m_environment(*m_task_context, m_program)
    {
        if (&program.context() != m_task_context->domain_context->policy_repository.get())
            throw std::invalid_argument("RuleEvaluators requires a program from the domain context repository.");
        size_t count = 0;
        for (const auto module_ : program.modules())
            for (const auto transition : module_.memory_transitions())
                count += transition.size();
        m_rules.reserve(count);
        m_policy_rules.reserve(count);
        for (const auto module_ : program.modules())
            for (const auto transition : module_.memory_transitions())
                for (const auto rule : transition)
                    if (m_rule_positions.try_emplace(rule.index(), m_rules.size()).second)
                        m_rules.push_back(std::visit([&](auto concrete) -> Evaluator { return prepare(concrete, rule); }, rule.variant()));
    }

    auto& environment() noexcept { return m_environment; }

    template<ExecutionStorageConcept<Kind> Storage, tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    auto make_context(Storage& storage, PlanningState planning_state)
    {
        return runir::kr::policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy> {
            &m_task_context, &storage, &m_environment, &m_do, &m_choose, std::move(planning_state)
        };
    }

    template<ExecutionStorageConcept<Kind> Storage,
             ExecutionStateViewConcept<Storage> State,
             typename Emit,
             policy::StopConcept Stop,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool for_each_successor(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                            State state,
                            const Emit& emit,
                            const Stop& stop)
    {
        const auto& planning_state = context.planning_state;
        m_policy_rules.clear();
        // Pruning takes precedence over every ordinary rule, including caller-return fallback.
        bool backtracked = false;
        const auto emit_backtrack = [&]<typename Failure>(Failure&& failure)
        {
            backtracked = true;
            return emit(std::forward<Failure>(failure));
        };
        for (const auto rule : source_rules(state))
        {
            if (stop())
                return false;
            if (!std::holds_alternative<policy::RuleView<BacktrackTag>>(rule.variant()))
                continue;
            if (!with_rule(rule,
                           [&]<typename Concrete>(const Concrete& concrete)
                           {
                               if constexpr (std::same_as<Concrete, BacktrackRuleEvaluator<Kind>>)
                                   return concrete.emit(context, state, emit_backtrack, stop);
                               return true;
                           }))
                return false;
            if (backtracked)
                return true;
        }
        for (const auto rule : source_rules(state))
        {
            if (stop())
                return false;
            if (!with_rule(rule,
                           [&]<typename Concrete>(const Concrete& concrete)
                           {
                               if constexpr (std::same_as<Concrete, BacktrackRuleEvaluator<Kind>>)
                                   return true;
                               if constexpr (std::same_as<Concrete, PolicyRuleEvaluator<Kind>>)
                               {
                                   if (policy::rule_is_applicable(concrete.rule(), state, planning_state, *context.environment))
                                       m_policy_rules.push_back(concrete);
                                   return true;
                               }
                               else
                                   return concrete.emit(context, state, emit, stop);
                           }))
                return false;
        }
        if (m_policy_rules.empty())
            return true;
        // Each successor is generated once for the complete Policy batch.
        auto& generator = *m_task_context->search_context->successor_generator;
        // Tyr reads a source from a node: one for every binding of this state.
        const auto planning_node = tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::node<Kind>(planning_state), &planning_state.context());
        // Each successor is generated from the enumeration's evaluation (a generator holds one at a time).
        const auto actions = generator.applicable_actions(planning_node);
        const auto visit = [&](tyr::planning::ActionBindingView<Kind> binding)
        {
            if (stop())
                return false;
            const auto candidate = context.storage->successor(actions, binding);
            const auto borrowed_candidate = policy::LabeledNode<Kind, typename Storage::PlanningNode, tyr::planning::ActionBindingView<Kind>> { binding, candidate };
            context.environment->reset_target();
            auto label = std::optional<tyr::formalism::ActionRowView> {};
            for (const auto& evaluator : m_policy_rules)
            {
                if (stop())
                    return false;
                if (!matches(evaluator, context, state, actions, borrowed_candidate))
                    continue;
                if (stop())
                    return false;
                if (!label)
                    label = tyr::planning::intern(*m_task_context->search_context->task->repository(), binding, m_task_context->search_context->builder);
                const auto labeled = policy::LabeledNode<Kind, typename Storage::PlanningNode> { *label, candidate };
                auto step = detail::planning_step(context, state, labeled, evaluator.get_variant(), evaluator.rule().target());
                if (step && !emit(std::move(*step)))
                    return false;
            }
            return true;
        };
        return generator.for_each_applicable_action_binding(actions, std::ref(visit));
    }

    template<ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate>
    std::optional<RuleVariantView> matching_rule(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                                                 State state,
                                                 const policy::LabeledNode<Kind, Candidate>& candidate)
    {
        for (const auto rule : source_rules(state))
        {
            const auto variant = rule.variant();
            if (std::holds_alternative<policy::RuleView<BacktrackTag>>(variant)
                && policy::rule_is_applicable(std::get<policy::RuleView<BacktrackTag>>(variant), state, context.planning_state, *context.environment))
                return std::nullopt;
        }
        // A candidate given from outside an enumeration: its binding is checked with an evaluation of its own.
        const auto& search = *(*context.task_context)->search_context;
        const auto node = tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::node<Kind>(context.planning_state), &context.planning_state.context());
        const auto actions = search.successor_generator->applicable_actions(
            node,
            tyr::planning::ActionBindingFilter<Kind> { .action = tyr::formalism::action_of(candidate.label()), .accept = {}, .stop = {} });
        for (const auto rule : source_rules(state))
        {
            const auto matched = with_rule(rule,
                                           [&](const auto& concrete) -> std::optional<RuleVariantView>
                                           {
                                               if (matches(concrete, context, state, actions, candidate))
                                                   return concrete.get_variant();
                                               return std::nullopt;
                                           });
            if (matched)
                return matched;
        }
        return std::nullopt;
    }

    template<ExecutionStorageConcept<Kind> Storage,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate>
    auto apply(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
               State state,
               RuleVariantView rule,
               const std::optional<policy::LabeledNode<Kind, Candidate>>& candidate)
    {
        using Result = std::optional<policy::ProgramStep<Kind, StorageStoredState<Storage>>>;
        return with_rule(rule,
                         [&]<typename Concrete>(const Concrete& evaluator) -> Result
                         {
                             using Tag = typename Concrete::RuleTag;
                             if constexpr (std::same_as<Tag, ActionTag> || std::same_as<Tag, DoTag> || std::same_as<Tag, PolicyTag>
                                           || std::same_as<Tag, CruleTag>)
                             {
                                 if (!candidate)
                                     return {};
                                 const auto& search = *(*context.task_context)->search_context;
                                 const auto node = tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::node<Kind>(context.planning_state),
                                                                                             &context.planning_state.context());
                                 if (!matches(evaluator,
                                              context,
                                              state,
                                              search.successor_generator->applicable_actions(
                                                  node,
                                                  tyr::planning::ActionBindingFilter<Kind> { .action = tyr::formalism::action_of(candidate->label()),
                                                                                             .accept = {},
                                                                                             .stop = {} }),
                                              *candidate))
                                     return {};
                                 return detail::planning_step(context, state, *candidate, rule, evaluator.rule().target());
                             }
                             else
                             {
                                 auto result = Result {};
                                 evaluator.emit(
                                     context,
                                     state,
                                     [&](auto expansion)
                                     {
                                         if constexpr (ChooseRuleView<RuleView<Tag>>)
                                             result = evaluator.choice_step(context, state, expansion);
                                         else
                                             result = std::move(expansion);
                                         return false;
                                     },
                                     [] { return false; });
                                 return result;
                             }
                         });
    }

    template<runir::kr::dl::ConceptOrRoleTag Category,
             ExecutionStorageConcept<Kind> Storage,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    auto apply_choice(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context, State state, const Choice<Category>& choice)
    {
        using Step = policy::ProgramStep<Kind, StorageStoredState<Storage>>;
        return with_rule(choice.rule(),
                         [&]<typename Concrete>(const Concrete& evaluator) -> Step
                         {
                             if constexpr (std::same_as<Concrete, ChooseRuleEvaluator<Kind, Category>>)
                                 return evaluator.choice_step(context, state, choice);
                             else
                                 throw std::invalid_argument("Choice requires a rule of its binding category.");
                         });
    }
};

}  // namespace runir::kr::policy::detail

#endif
