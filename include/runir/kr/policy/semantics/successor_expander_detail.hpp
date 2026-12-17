// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_SUCCESSOR_EXPANDER_DETAIL_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_SUCCESSOR_EXPANDER_DETAIL_HPP_

#include "runir/datasets/state_graph.hpp"
#include "runir/kr/declarations.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/features/semantics/relations.hpp"
#include "runir/kr/policy/semantics/compatibility.hpp"
#include "runir/kr/features/semantics/evaluation.hpp"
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
#include <array>
#include <boost/mp11.hpp>
#include <concepts>
#include <cstddef>
#include <functional>
#include <optional>
#include <ranges>
#include <span>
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

/// The tuples a choice binds its register to in turn, flat: `arity` objects each (a nullary register's one tuple is
/// empty, so their number is kept).
struct RegisterBindings
{
    std::size_t arity = 0;
    std::size_t count = 0;
    urd::Store<urd::sequence<ygg::Value>, urd::contiguous> values;

    /// None yet, of a register of `arity_`.
    void clear(std::size_t arity_) noexcept
    {
        arity = arity_;
        count = 0;
        values.clear();
    }

    /// The tuples of a set of object tuples of the register's arity (any form), in its order.
    void assign(const runir::kr::features::Value<runir::kr::features::RelationTag>& value)
    {
        clear(arity);
        // A nullary relation holds the empty tuple or nothing.
        if (arity == 0)
        {
            count = runir::kr::features::empty(value) ? 0 : 1;
            return;
        }
        runir::kr::features::for_each_tuple(value,
                                            [&](const auto& tuple)
                                            {
                                                for (const auto element : tuple)
                                                    values.push_back(element);
                                                ++count;
                                                return true;
                                            });
    }

    [[nodiscard]] std::span<const ygg::Value> at(std::size_t position) const noexcept
    { return std::span<const ygg::Value>(values.data() + (position * arity), arity); }

    /// The tuple at `position` moved to `admitted` (no later than it): compacting the tuples kept.
    void move(std::size_t position, std::size_t admitted) noexcept
    { std::copy_n(values.data() + (position * arity), arity, values.data() + (admitted * arity)); }

    /// Only the first `kept` tuples.
    void truncate(std::size_t kept)
    {
        count = kept;
        values.resize(kept * arity);
    }

    void swap(std::size_t lhs, std::size_t rhs) noexcept
    { std::swap_ranges(values.data() + (lhs * arity), values.data() + ((lhs + 1) * arity), values.data() + (rhs * arity)); }
};

/// Retains candidate bindings while child evaluations clear their denotation caches.
/// The expander owns the binding pool and must outlive the choice in every memorization mode.
struct Choice
{
private:
    urd::unique_slot_ptr<RegisterBindings> m_bindings;
    RuleVariantView m_rule;
    size_t m_position = 0;

public:
    Choice(RuleVariantView rule_, std::size_t arity, urd::Store<urd::slots<RegisterBindings>>& pool) : m_bindings(pool.make_unique()), m_rule(rule_)
    { m_bindings->clear(arity); }

    [[nodiscard]] RuleVariantView rule() const noexcept { return m_rule; }

    RegisterBindings& bindings() noexcept { return *m_bindings; }

    [[nodiscard]] const RegisterBindings& bindings() const noexcept { return *m_bindings; }

    [[nodiscard]] bool exhausted() const noexcept { return m_position == bindings().count; }

    [[nodiscard]] std::span<const ygg::Value> current() const
    {
        if (exhausted())
            throw std::out_of_range("Choice::current: no alternative left");
        return bindings().at(m_position);
    }

    void advance() noexcept { ++m_position; }

    [[nodiscard]] bool has_alternatives() const noexcept { return bindings().count > 1; }

    [[nodiscard]] size_t count() const noexcept { return bindings().count; }
};

/// The rule kinds that name an action schema of the domain.
template<typename Tag>
concept ActionSchemaRuleKind = std::same_as<Tag, ActionTag> || std::same_as<Tag, DoTag> || std::same_as<Tag, CruleTag>;

/// A rule of the program prepared for evaluation: its view and its variant, and what it resolves once (the action
/// schema an action, do or concept rule names; the module a call rule calls).
template<RuleKind Tag>
struct PreparedRule
{
    using RuleTag = Tag;

    RuleView<Tag> rule;
    RuleVariantView variant;
};

template<ActionSchemaRuleKind Tag>
struct PreparedRule<Tag>
{
    using RuleTag = Tag;

    RuleView<Tag> rule;
    RuleVariantView variant;
    tyr::formalism::ActionVariantView<tyr::LiftedTag> action;
};

template<>
struct PreparedRule<CallTag>
{
    using RuleTag = CallTag;

    RuleView<CallTag> rule;
    RuleVariantView variant;
    std::optional<ModuleView> callee;
};

struct ChooseRuleWorkspace
{
    urd::Store<urd::slots<RegisterBindings>> bindings;
    urd::Store<urd::sequence<ygg::uint_t>> order_scores;
    urd::Store<urd::sequence<size_t>> order_indices;
};

struct DoRuleWorkspace
{
    urd::Store<urd::sequence<runir::kr::features::Value<runir::kr::features::RelationTag>>> denotations;
};

/// Load and Choose bind one register to a tuple: `source`'s registers written into caller-owned scratch, the register's
/// flag set and its objects the tuple's.
template<tyr::TaskKind Kind, BindingRuleKind Tag, urd::ReadsAs<runir::kr::features::ValueRow> R, ExecutionStorageConcept<Kind> Storage>
auto bound_registers(RuleView<Tag> rule, const R& source, std::span<const ygg::Value> tuple, runir::kr::features::ValueRowBuilder& registers, Storage& storage)
{
    runir::kr::features::assign_row(registers, source);
    const auto column = static_cast<std::size_t>(ygg::uint_t(rule.slot().identifier().value));
    registers.values[column] = ygg::encode_value(true);
    for (std::size_t i = 0; i < tuple.size(); ++i)
        registers.values[column + 1 + i] = tuple[i];
    return storage.registers(registers);
}

inline void require_applicable(tyr::planning::ActionBindingStatus status)
{
    if (status == tyr::planning::ActionBindingStatus::OUTSIDE_PARAMETER_DOMAIN)
        throw std::logic_error("Action rule: object is outside the action parameter domain.");
    if (status != tyr::planning::ActionBindingStatus::APPLICABLE)
        throw std::logic_error("Action rule: offered action is not applicable.");
}

/// Whether a call passes as many arguments of each category as its callee declares (relation arities are checked when
/// parsing).
inline bool arguments_match(ModuleView callee, RuleView<CallTag> rule)
{
    auto relations = std::size_t { 0 };
    auto booleans = std::size_t { 0 };
    auto numericals = std::size_t { 0 };
    for (const auto& argument : rule.arguments())
        std::visit(
            [&]<typename FeatureTag, typename FC>(urd::index_view<runir::kr::features::Feature<FeatureTag>, FC> /*feature*/)
            {
                if constexpr (std::same_as<FeatureTag, runir::kr::features::RelationTag>)
                    ++relations;
                else if constexpr (std::same_as<FeatureTag, runir::kr::features::BooleanTag>)
                    ++booleans;
                else
                    ++numericals;
            },
            argument);
    return relations == callee.template arguments<runir::kr::features::RelationTag>().size()
           && booleans == callee.template arguments<runir::kr::features::BooleanTag>().size()
           && numericals == callee.template arguments<runir::kr::features::NumericalTag>().size();
}

/// The object a concept rule's reference names: a binding's argument, or the object of a register of arity 1 (none while
/// it is unbound).
template<urd::ReadsAs<runir::kr::features::ValueRow> R, ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
std::optional<urd::index<tyr::formalism::Object>> referenced_object(const auto& reference, const R& registers, Binding binding)
{
    return std::visit(
        [&]<typename Reference>(const Reference& written) -> std::optional<urd::index<tyr::formalism::Object>>
        {
            if constexpr (std::same_as<Reference, ArgumentPosition>)
                // An object column: the object's index.
                return urd::index<tyr::formalism::Object>(static_cast<ygg::uint_t>(binding.value(written.value)));
            else
                return urd::visit_view(registers,
                                       [&](const auto& row) -> std::optional<urd::index<tyr::formalism::Object>>
                                       {
                                           const auto column = static_cast<std::size_t>(ygg::uint_t(written.identifier().value));
                                           if (!runir::kr::features::register_bound(row, column))
                                               return std::nullopt;
                                           return urd::index<tyr::formalism::Object>(static_cast<ygg::uint_t>(row.value(column + 1)));
                                       });
        },
        reference);
}

template<ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding, typename ConceptDenotations>
bool action_matches_do_arguments(RuleView<DoTag> rule, Binding action, const ConceptDenotations& denotations)
{
    if (urd::visit_view(action.relation(), [](const auto& relation) { return relation.name(); }) != rule.action_name())
        return false;
    if (action.values().size() != denotations.size())
        return false;
    // The canonical values of its object columns are the objects' indices (a lifted binding may be borrowed, its pool not
    // yet made, so it is not read typed).
    for (size_t i = 0; i < denotations.size(); ++i)
        if (!runir::kr::features::contains_tuple(denotations[i], std::array { action.value(i) }))
            return false;
    return true;
}

/// The prepared rules of a program for a task, and what evaluating them uses: the execution storage, the feature
/// evaluation environment and the rules' scratch. A rule's evaluation is a member overloaded on its prepared rule, so
/// it reaches all of these directly. Records stay in place after construction; pending Choices borrow this owner's
/// pools.
template<tyr::TaskKind Kind,
         ExecutionStorageConcept<Kind> Storage,
         runir::kr::features::EvaluationModeTag Mode = runir::kr::features::DeltaEvaluationTag>
class RuleEvaluators
{
    using PreparedRules = boost::mp11::mp_list<PreparedRule<LoadTag>,
                                               PreparedRule<PolicyTag>,
                                               PreparedRule<ControlTag>,
                                               PreparedRule<DoTag>,
                                               PreparedRule<CallTag>,
                                               PreparedRule<ChooseTag>,
                                               PreparedRule<ActionTag>,
                                               PreparedRule<BacktrackTag>,
                                               PreparedRule<CruleTag>>;
    using Prepared = boost::mp11::mp_apply<std::variant, PreparedRules>;
    using Step = policy::ProgramStep<Kind, StorageStoredState<Storage>>;

    runir::kr::TaskContextPtr<Kind> m_task_context;
    ProgramView m_program;
    Storage m_storage;
    EvaluationEnvironment<Kind, Mode> m_environment;
    urd::Store<urd::sequence<Prepared>> m_rules;
    /// Where in m_rules the prepared rule of a rule of the program is.
    urd::Store<urd::map<urd::index<policy::RuleVariant>, std::size_t>, urd::dense> m_rule_positions;
    ChooseRuleWorkspace m_choose;
    DoRuleWorkspace m_do;
    urd::Store<urd::sequence<PreparedRule<PolicyTag>>> m_policy_rules;

    template<RuleKind Tag>
    PreparedRule<Tag> prepare(RuleView<Tag> rule, RuleVariantView variant)
    {
        if constexpr (ActionSchemaRuleKind<Tag>)
        {
            for (const auto action : m_task_context->search_context->task->task().domain().actions())
                if (action.name().str() == rule.action_name())
                    return PreparedRule<Tag> { rule, variant, action };
            if constexpr (std::same_as<Tag, ActionTag>)
                throw std::logic_error("Action rule: action schema does not exist in the domain.");
            else if constexpr (std::same_as<Tag, DoTag>)
                throw std::logic_error("Do rule: action schema does not exist in the domain.");
            else
                throw std::logic_error("Concept rule: action schema does not exist in the domain.");
        }
        else if constexpr (std::same_as<Tag, CallTag>)
            return PreparedRule<Tag> { rule, variant, m_program.find_module(rule.callee()) };
        else
            return PreparedRule<Tag> { rule, variant };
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
        requires boost::mp11::mp_all_of_q<PreparedRules, boost::mp11::mp_bind_front<std::is_invocable, Function>>::value
    decltype(auto) with_rule(RuleVariantView rule, Function function)
    {
        if (const auto found = find_rule(rule); found != m_rules.end())
            return std::visit(function, std::as_const(*found));
        // Direct application historically accepts rules outside the prepared program.
        return std::visit(
            [&](auto concrete) -> decltype(auto)
            {
                const auto prepared = prepare(concrete, rule);
                return function(prepared);
            },
            rule.variant());
    }

    // Contexts over a state and its planning state.

    /// The task's objects, which resolve the objects of a relation read as elements.
    const tyr::formalism::Repository& objects() const
    { return *m_task_context->search_context->task->repository(); }

    template<urd::ViewOf<ProgramState<Kind>> State, tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    auto make_state_context(State state, const PlanningState& planning_state)
    {
        m_environment.select_source(state);
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_)
                               { return m_environment.make_state_context(*m_task_context, planning_state, module_.arguments(), module_.registers()); });
    }

    /// From the planning state to a candidate's (its storage's successor: of another state type, where this one is
    /// registered and the storage builds its successors).
    template<urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    auto make_transition_context(State state, const PlanningState& planning_state, const policy::LabeledNode<Kind, Candidate, Binding>& candidate)
    {
        m_environment.select_source(state);
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_)
                               {
                                   return m_environment.make_transition_context(*m_task_context,
                                                                                planning_state,
                                                                                candidate.node().state().unpack(),
                                                                                module_.arguments(),
                                                                                module_.registers(),
                                                                                module_.registers());
                               });
    }

    /// The histories after `state`'s planning transition to `candidate` (policy::detail::next_histories), with
    /// `progress` required of the candidate's binding (a concept rule's).
    template<urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    std::optional<policy::HistoriesView>
    planning_histories(State state, const PlanningState& planning_state, const policy::LabeledNode<Kind, Candidate, Binding>& candidate, bool progress)
    {
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_) -> std::optional<policy::HistoriesView>
                               {
                                   const auto mod = urd::interned_view(module_.mod());
                                   const auto previous = urd::interned_view(module_.histories());
                                   if (!mod.indexical())
                                       return previous;
                                   m_environment.select_source(state);
                                   m_environment.reset_target();
                                   auto transition = m_environment.make_transition_context(*m_task_context,
                                                                                           planning_state,
                                                                                           candidate.node().state().unpack(),
                                                                                           module_.arguments(),
                                                                                           module_.registers(),
                                                                                           module_.registers());
                                   return policy::detail::next_histories(*m_task_context,
                                                                         mod,
                                                                         previous,
                                                                         transition,
                                                                         progress ? std::optional(candidate.label()) : std::optional<Binding>());
                               });
    }

    /// The histories after `state`'s registers become `target_registers` (a load's or a choice's binding), its planning
    /// state the same (policy::detail::next_histories).
    template<urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             urd::ReadsAs<runir::kr::features::ValueRow> R>
    std::optional<policy::HistoriesView> binding_histories(State state, const PlanningState& planning_state, const R& target_registers)
    {
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_) -> std::optional<policy::HistoriesView>
                               {
                                   const auto mod = urd::interned_view(module_.mod());
                                   const auto previous = urd::interned_view(module_.histories());
                                   if (!mod.indexical())
                                       return previous;
                                   m_environment.select_source(state);
                                   m_environment.reset_target();
                                   auto transition = m_environment.make_transition_context(*m_task_context,
                                                                                           planning_state,
                                                                                           planning_state,
                                                                                           module_.arguments(),
                                                                                           module_.registers(),
                                                                                           target_registers);
                                   return policy::detail::next_histories(*m_task_context,
                                                                         mod,
                                                                         previous,
                                                                         transition,
                                                                         std::optional<tyr::formalism::ActionRowView>());
                               });
    }

    /// Whether a binding rule's effects hold of `state`'s registers becoming `registers`.
    template<BindingRuleKind Tag,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             urd::ReadsAs<runir::kr::features::ValueRow> R>
    bool binding_effects_match(RuleView<Tag> rule, State state, const PlanningState& planning_state, const R& registers)
    {
        if (rule.effects().empty())
            return true;
        m_environment.reset_target();
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_)
                               {
                                   auto transition = m_environment.make_transition_context(*m_task_context,
                                                                                           planning_state,
                                                                                           planning_state,
                                                                                           module_.arguments(),
                                                                                           module_.registers(),
                                                                                           registers);
                                   return is_compatible_with<Kind>(rule, transition);
                               });
    }

    /// The step of `rule` to a planning successor, unless its module's histories reject it (a concept rule's also
    /// requires progress: next_histories).
    template<urd::ViewOf<ProgramState<Kind>> State, tyr::planning::StateBuilderViewConcept<Kind> PlanningState, typename PlanningNode>
    std::optional<Step> planning_step(State state,
                                      const PlanningState& planning_state,
                                      const policy::LabeledNode<Kind, PlanningNode>& successor,
                                      RuleVariantView rule,
                                      MemoryStateView memory_state)
    {
        const auto histories = planning_histories(state, planning_state, successor, std::holds_alternative<RuleView<CruleTag>>(rule.variant()));
        if (!histories)
            return std::nullopt;
        auto target = urd::visit_view(state.module_state(),
                                      [&](const auto& module_)
                                      {
                                          return m_storage.store(successor.node().state().unpack(),
                                                                 module_.mod(),
                                                                 memory_state,
                                                                 module_.registers(),
                                                                 module_.arguments(),
                                                                 *histories,
                                                                 call_stack(state));
                                      });
        auto step = applied<Kind, Storage>(std::move(target), rule, m_task_context);
        if constexpr (policy::PackableSuccessor<policy::LabeledNode<Kind, PlanningNode>, tyr::planning::StateRepository<Kind>>)
            step.planning_successor = successor.pack(*m_task_context->search_context->state_repository);
        step.state_transition = urd::data<datasets::StateGraphEdgeLabel> { successor.label(), static_cast<ygg::float_t>(1) };
        return std::optional<Step>(std::move(step));
    }

    // Action rules: the bindings a query offers of an action schema.

    template<urd::ViewOf<ProgramState<Kind>> State, tyr::planning::StateBuilderViewConcept<Kind> PlanningState, typename Candidate>
    bool effects_hold(const PreparedRule<ActionTag>& prepared, State state, const PlanningState& planning_state, const Candidate& candidate)
    {
        m_environment.reset_target();
        auto transition = urd::visit_view(state.module_state(),
                                          [&](const auto& activation)
                                          {
                                              return m_environment.make_transition_context(*m_task_context,
                                                                                           planning_state,
                                                                                           candidate.state().unpack(),
                                                                                           activation.arguments(),
                                                                                           activation.registers(),
                                                                                           activation.registers());
                                          });
        return all_effects_hold<Kind>(prepared.rule.effects(), transition);
    }

    template<policy::EmitConcept<Step> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool expand(const PreparedRule<ActionTag>& prepared, State state, const PlanningState& planning_state, const Emit& emit, const Stop& stop)
    {
        const auto rule = prepared.rule;
        if (!policy::rule_is_applicable(rule, state, planning_state, *m_task_context, m_environment))
            return true;
        auto state_context = make_state_context(state, planning_state);
        // Tyr reads a source from a node: one for every offer of this state. Policy applicability has no carried path metric.
        const auto planning_node = tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::node<Kind>(planning_state), &planning_state.context());
        auto& search = *m_task_context->search_context;
        // The offered binding (the action and a tuple's objects), read through the planning repository when checked.
        auto offer_builder = search.builder.template checkout<ygg::Row<tyr::formalism::ActionVariant<tyr::LiftedTag>>>();
        offer_builder->relation = prepared.action;
        return runir::kr::features::for_each_tuple(
            evaluate<Kind>(rule.feature(), state_context),
            [&](const auto& values) -> bool
            {
                if (stop())
                    return false;
                offer_builder->values.assign(std::ranges::begin(values), std::ranges::end(values));
                const auto offer = urd::resolve(*offer_builder, *planning_state.context().task()->repository());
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
                const auto candidate = m_storage.successor(actions, *binding);
                // Effects filter the offered transitions, as for Do rules.
                if (!effects_hold(prepared, state, planning_state, candidate))
                    return true;
                const auto labeled = policy::LabeledNode<Kind, typename Storage::PlanningNode> { *binding, candidate };
                auto step = planning_step(state, planning_state, labeled, prepared.variant, rule.target());
                return !step || emit(std::move(*step));
            });
    }

    template<urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool matches(const PreparedRule<ActionTag>& prepared,
                 State state,
                 const PlanningState& planning_state,
                 const tyr::planning::ApplicableActions<Kind>& actions,
                 const policy::LabeledNode<Kind, Candidate, Binding>& candidate)
    {
        const auto rule = prepared.rule;
        const auto action = candidate.label().relation();
        if (!policy::rule_is_applicable(rule, state, planning_state, *m_task_context, m_environment) || !urd::is_interned_as(action, prepared.action))
            return false;
        auto state_context = make_state_context(state, planning_state);
        const auto& label = candidate.label();
        // Object columns: their canonical values (a row of another arity is in none).
        const auto offered = label.values() | std::views::transform([](auto object) { return ygg::encode_value(object); });
        if (!runir::kr::features::contains_tuple(evaluate<Kind>(rule.feature(), state_context), offered))
            return false;
        const auto& search = *m_task_context->search_context;
        require_applicable(search.successor_generator->check_action_binding(actions, candidate.label()));
        return effects_hold(prepared, state, planning_state, candidate.node());
    }

    // Backtrack rules: a failure where they apply.

    template<policy::EmitConcept<Step> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool expand(const PreparedRule<BacktrackTag>& prepared, State state, const PlanningState& planning_state, const Emit& emit, const Stop& stop)
    {
        if (!policy::rule_is_applicable(prepared.rule, state, planning_state, *m_task_context, m_environment))
            return true;
        if (stop())
            return false;
        auto failure = make_step<Kind, Storage>(policy::ProgramOutcome::FAILURE, m_storage.retain(state), m_task_context);
        failure.rule = prepared.variant;
        return emit(std::move(failure));
    }

    // Call rules: the callee's activation over the planning state, the caller saved.

    /// The row of a call's arguments in the caller's context: its relation arguments (each interned as a relation of the
    /// feature's arity, whatever its form, its identifier the column), then its Boolean, then its numerical ones, each
    /// in call order (the callee's ArgumentIdentifier<C> their columns).
    template<urd::ViewOf<ProgramState<Kind>> State, tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    runir::kr::features::ValueRowView evaluate_call_arguments(RuleView<CallTag> rule, State state, const PlanningState& planning_state)
    {
        auto state_context = urd::visit_view(state.module_state(),
                                             [&](const auto& module_)
                                             { return m_environment.make_call_context(*m_task_context, planning_state, module_.arguments(), module_.registers()); });
        auto relations = urd::Store<urd::sequence<ygg::Value>>();
        auto booleans = urd::Store<urd::sequence<ygg::Value>>();
        auto numericals = urd::Store<urd::sequence<ygg::Value>>();
        for (const auto& argument : rule.arguments())
            std::visit(
                [&]<typename FeatureTag, typename FC>(urd::index_view<runir::kr::features::Feature<FeatureTag>, FC> feature)
                {
                    const auto value = runir::kr::features::evaluate<Kind>(feature, state_context);
                    if constexpr (std::same_as<FeatureTag, runir::kr::features::RelationTag>)
                        relations.push_back(ygg::encode_value(runir::kr::features::intern_relation_value(*m_task_context->value_repository,
                                                                                                         m_task_context->value_builder,
                                                                                                         value,
                                                                                                         runir::kr::features::arity(feature))
                                                                  .value));
                    else if constexpr (std::same_as<FeatureTag, runir::kr::features::BooleanTag>)
                        booleans.push_back(ygg::encode_value(value));
                    else
                        numericals.push_back(ygg::encode_value(value));
                },
                argument);
        auto types = urd::Store<urd::sequence<ygg::TypeId>>();
        for (std::size_t i = 0; i < relations.size(); ++i)
            types.push_back(ygg::type_id<ygg::uint_t>);
        for (std::size_t i = 0; i < booleans.size(); ++i)
            types.push_back(ygg::type_id<bool>);
        for (std::size_t i = 0; i < numericals.size(); ++i)
            types.push_back(ygg::type_id<ygg::uint_t>);
        auto row = zero_row(*m_task_context, types);
        auto column = std::size_t { 0 };
        for (const auto& part : { std::cref(relations), std::cref(booleans), std::cref(numericals) })
            for (const auto value : part.get())
                row->values[column++] = value;
        return intern_row(*m_task_context, *row);
    }

    /// The row of the values of the rule's effect features at the call (a column per effect, in effect order), in the
    /// caller's context: the return checks the effects against them.
    template<urd::ViewOf<ProgramState<Kind>> State, tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    runir::kr::features::ValueRowView evaluate_call_values(RuleView<CallTag> rule, State state, const PlanningState& planning_state)
    {
        auto state_context = urd::visit_view(state.module_state(),
                                             [&](const auto& module_)
                                             { return m_environment.make_call_context(*m_task_context, planning_state, module_.arguments(), module_.registers()); });
        auto types = urd::Store<urd::sequence<ygg::TypeId>>();
        auto values = urd::Store<urd::sequence<ygg::Value>>();
        for (const auto effect : rule.effects())
            std::visit(
                [&]<runir::kr::features::FeatureTag FeatureTag, typename ObservationTag, typename EC>(
                    urd::index_view<runir::kr::policy::ConcreteEffect<FeatureTag, ObservationTag>, EC> concrete)
                {
                    const auto value = runir::kr::features::evaluate<Kind>(concrete.feature(), state_context);
                    types.push_back(ygg::type_id<runir::kr::features::Value<FeatureTag>>);
                    values.push_back(ygg::encode_value(value));
                },
                effect);
        auto row = zero_row(*m_task_context, types);
        for (std::size_t column = 0; column < values.size(); ++column)
            row->values[column] = values[column];
        return intern_row(*m_task_context, *row);
    }

    template<policy::EmitConcept<Step> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool expand(const PreparedRule<CallTag>& prepared, State state, const PlanningState& planning_state, const Emit& emit, const Stop& stop)
    {
        const auto rule = prepared.rule;
        if (!policy::rule_is_applicable(rule, state, planning_state, *m_task_context, m_environment))
            return true;
        auto arguments = evaluate_call_arguments(rule, state, planning_state);
        const auto callee = prepared.callee;
        if (stop())
            return false;
        if (!callee || !arguments_match(*callee, rule))
            return emit(make_step<Kind, Storage>(policy::ProgramOutcome::MALFORMED_CALL, m_storage.retain(state), m_task_context));

        const auto values = evaluate_call_values(rule, state, planning_state);
        auto caller = m_storage.save_caller(state, rule.target(), rule, values);
        auto registers = empty_registers(*m_task_context, *callee);
        auto target = m_storage.store(planning_state,
                                      *callee,
                                      callee->entry_memory_state(),
                                      m_storage.registers(*registers),
                                      arguments,
                                      fresh_histories(*m_task_context, *callee),
                                      std::optional(caller));
        return emit(applied<Kind, Storage>(std::move(target), prepared.variant, m_task_context));
    }

    // Choose rules: a choice among a feature's values, each binding a register.

    /// Resume a retained choice after child search; expand() only enumerates and prepares its alternatives.
    /// Bind a register and move memory while preserving the planning state and caller stack.
    template<ExecutionStateViewConcept<Storage> State, tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    Step choice_step(const PreparedRule<ChooseTag>& prepared, State state, const PlanningState& planning_state, const Choice& choice)
    {
        if (choice.exhausted())
        {
            auto failure = make_step<Kind, Storage>(policy::ProgramOutcome::FAILURE, m_storage.retain(state), m_task_context);
            failure.rule = choice.rule();
            return failure;
        }
        const auto rule = prepared.rule;
        auto registers = m_task_context->value_builder.relations().template checkout<runir::kr::features::ValueRow>();
        const auto target_registers =
            urd::visit_view(state.module_state(),
                            [&](const auto& module_) { return bound_registers<Kind>(rule, module_.registers(), choice.current(), *registers, m_storage); });
        // Its alternatives were admitted as they were chosen from (emit_choice).
        const auto histories = binding_histories(state, planning_state, target_registers);
        if (!histories)
            throw std::logic_error("Choice: an admitted alternative's histories reject it.");
        auto target = urd::visit_view(state.module_state(),
                                      [&](const auto& module_)
                                      {
                                          return m_storage.store(planning_state,
                                                                 module_.mod(),
                                                                 rule.target(),
                                                                 target_registers,
                                                                 module_.arguments(),
                                                                 *histories,
                                                                 call_stack(state));
                                      });
        return applied<Kind, Storage>(std::move(target), choice.rule(), m_task_context);
    }

    /// Ordering is evaluated after binding, and only rearranges the admitted values.
    template<policy::EmitConcept<Choice> Emit,
             policy::StopConcept Stop,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool emit_choice(const PreparedRule<ChooseTag>& prepared,
                     State state,
                     const PlanningState& planning_state,
                     const runir::kr::features::Value<runir::kr::features::RelationTag>& value,
                     const Emit& emit,
                     const Stop& stop)
    {
        const auto rule = prepared.rule;
        auto& workspace = m_choose;
        auto choice = Choice(prepared.variant, runir::kr::features::arity(rule.feature()), workspace.bindings);
        choice.bindings().assign(value);
        if (stop())
            return false;
        // Its alternatives are those its effects and its module's histories admit (next_histories).
        const auto indexical = urd::visit_view(state.module_state(), [](const auto& module_) { return urd::interned_view(module_.mod()).indexical(); });
        if (!rule.effects().empty() || indexical)
        {
            auto registers = m_task_context->value_builder.relations().template checkout<runir::kr::features::ValueRow>();
            auto& bindings = choice.bindings();
            auto admitted = std::size_t { 0 };
            for (std::size_t position = 0; position < bindings.count; ++position)
            {
                if (stop())
                    return false;
                const auto target_registers = urd::visit_view(state.module_state(),
                                                              [&](const auto& module_)
                                                              { return bound_registers<Kind>(rule, module_.registers(), bindings.at(position), *registers, m_storage); });
                if (binding_effects_match(rule, state, planning_state, target_registers) && binding_histories(state, planning_state, target_registers))
                    bindings.move(position, admitted++);
            }
            bindings.truncate(admitted);
            if (stop())
                return false;
        }
        if (rule.order().empty() || !choice.has_alternatives())
            return emit(std::move(choice));

        // Flat scratch buffers are reused across choices; only ordered values survive in the DFS frame.
        workspace.order_scores.clear();
        workspace.order_indices.clear();
        const auto width = rule.order().size();
        auto registers = m_task_context->value_builder.relations().template checkout<runir::kr::features::ValueRow>();
        for (std::size_t position = 0; position < choice.bindings().count; ++position)
        {
            if (stop())
                return false;
            const auto target_registers =
                urd::visit_view(state.module_state(),
                                [&](const auto& activation)
                                { return bound_registers<Kind>(rule, activation.registers(), choice.bindings().at(position), *registers, m_storage); });
            m_environment.reset_target();
            auto transition = urd::visit_view(state.module_state(),
                                              [&](const auto& activation)
                                              {
                                                  return m_environment.make_transition_context(*m_task_context,
                                                                                               planning_state,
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
                    std::visit([&](auto feature) { return ygg::uint_t(evaluate<Kind>(feature, transition.target_context())); }, term.feature()));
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
                choice.bindings().swap(current, next);
                workspace.order_indices[current] = current;
                current = next;
            }
            workspace.order_indices[current] = current;
        }
        return !stop() && emit(std::move(choice));
    }

    template<policy::EmitConcept<Choice> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool expand(const PreparedRule<ChooseTag>& prepared, State state, const PlanningState& planning_state, const Emit& emit, const Stop& stop)
    {
        if (!policy::rule_is_applicable(prepared.rule, state, planning_state, *m_task_context, m_environment))
            return true;
        auto state_context = make_state_context(state, planning_state);
        return emit_choice(prepared, state, planning_state, evaluate<Kind>(prepared.rule.feature(), state_context), emit, stop);
    }

    // Control rules: a memory move without a planning step.

    /// Emit its memory move where its conditions hold: the same planning state, registers and arguments.
    template<policy::EmitConcept<Step> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool expand(const PreparedRule<ControlTag>& prepared, State state, const PlanningState& planning_state, const Emit& emit, const Stop& stop)
    {
        if (!policy::rule_is_applicable(prepared.rule, state, planning_state, *m_task_context, m_environment))
            return true;
        if (stop())
            return false;
        auto target = urd::visit_view(state.module_state(),
                                      [&](const auto& activation)
                                      {
                                          return m_storage.store(planning_state,
                                                                 activation.mod(),
                                                                 prepared.rule.target(),
                                                                 activation.registers(),
                                                                 activation.arguments(),
                                                                 urd::interned_view(activation.histories()),
                                                                 call_stack(state));
                                      });
        return emit(applied<Kind, Storage>(std::move(target), prepared.variant, m_task_context));
    }

    // Concept rules (docs/concept-policies.rst): one planning transition by its action, its x-conditions holding of the
    // binding's objects in the source, its x-effects in the transition, its effects too; its module's histories admit
    // it only with progress (next_histories).

    /// Whether its x-conditions hold of `binding` in `state`'s source context.
    template<urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool xconditions_hold(const PreparedRule<CruleTag>& prepared, State state, const PlanningState& planning_state, Binding binding)
    {
        auto source = make_state_context(state, planning_state);
        return urd::visit_view(state.module_state(),
                               [&](const auto& module_)
                               {
                                   for (const auto condition : prepared.rule.xconditions())
                                   {
                                       const auto found = referenced_object(condition.object(), module_.registers(), binding);
                                       if (!found
                                           || runir::kr::features::contains_tuple(evaluate<Kind>(condition.feature(), source), std::array { ygg::encode_value(*found) })
                                                  != (condition.operation() == ConditionOperation::BELONGS))
                                           return false;
                                   }
                                   return true;
                               });
    }

    /// Whether its x-effects and effects hold of the transition to `candidate`.
    template<urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool effects_hold(const PreparedRule<CruleTag>& prepared,
                      State state,
                      const PlanningState& planning_state,
                      const policy::LabeledNode<Kind, Candidate, Binding>& candidate)
    {
        auto transition = make_transition_context(state, planning_state, candidate);
        const auto xeffects_hold = urd::visit_view(state.module_state(),
                                                   [&](const auto& module_)
                                                   {
                                                       for (const auto effect : prepared.rule.xeffects())
                                                       {
                                                           const auto found = referenced_object(effect.object(), module_.registers(), candidate.label());
                                                           if (!found)
                                                               return false;
                                                           const auto before = runir::kr::features::contains_tuple(evaluate<Kind>(effect.feature(), transition.source_context()),
                                                                                                                 std::array { ygg::encode_value(*found) });
                                                           const auto after = runir::kr::features::contains_tuple(evaluate<Kind>(effect.feature(), transition.target_context()),
                                                                                                                std::array { ygg::encode_value(*found) });
                                                           if (effect.operation() == EffectOperation::ENTER ? (before || !after) : (!before || after))
                                                               return false;
                                                       }
                                                       return true;
                                                   });
        return xeffects_hold && is_compatible_with<Kind>(prepared.rule, transition);
    }

    template<policy::EmitConcept<Step> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool expand(const PreparedRule<CruleTag>& prepared, State state, const PlanningState& planning_state, const Emit& emit, const Stop& stop)
    {
        if (!policy::rule_is_applicable(prepared.rule, state, planning_state, *m_task_context, m_environment))
            return true;
        auto& search = *m_task_context->search_context;
        // Tyr reads a source from a node: one for every binding of this state.
        const auto planning_node = tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::node<Kind>(planning_state), &planning_state.context());
        const auto accept = [&](tyr::planning::ActionBindingView<Kind> binding) { return xconditions_hold(prepared, state, planning_state, binding); };
        auto filter = tyr::planning::ActionBindingFilter<Kind> {};
        filter.action = prepared.action;
        // By reference: a std::function holds a reference inline, and so allocates nothing.
        filter.accept = std::ref(accept);
        filter.stop = std::ref(stop);
        // Each successor is generated from the enumeration's evaluation (a generator holds one at a time).
        const auto actions = search.successor_generator->applicable_actions(planning_node, filter);
        const auto visit = [&](tyr::planning::ActionBindingView<Kind> binding)
        {
            if (stop())
                return false;
            const auto candidate = m_storage.successor(actions, binding);
            m_environment.reset_target();
            const auto borrowed = policy::LabeledNode<Kind, typename Storage::PlanningNode, tyr::planning::ActionBindingView<Kind>> { binding, candidate };
            if (!effects_hold(prepared, state, planning_state, borrowed))
                return true;
            if (stop())
                return false;
            const auto labeled =
                policy::LabeledNode<Kind, typename Storage::PlanningNode> { tyr::planning::intern(*search.task->repository(), binding, search.builder), candidate };
            auto step = planning_step(state, planning_state, labeled, prepared.variant, prepared.rule.target());
            return !step || emit(std::move(*step));
        };
        return search.successor_generator->for_each_applicable_action_binding(actions, std::ref(visit));
    }

    template<urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool matches(const PreparedRule<CruleTag>& prepared,
                 State state,
                 const PlanningState& planning_state,
                 const tyr::planning::ApplicableActions<Kind>& /*actions*/,
                 const policy::LabeledNode<Kind, Candidate, Binding>& candidate)
    {
        if (!policy::rule_is_applicable(prepared.rule, state, planning_state, *m_task_context, m_environment))
            return false;
        if (!urd::is_interned_as(candidate.label().relation(), prepared.action))
            return false;
        return xconditions_hold(prepared, state, planning_state, candidate.label()) && effects_hold(prepared, state, planning_state, candidate);
    }

    // Do rules: the bindings of an action schema whose objects are in the rule's argument concepts.

    template<urd::ViewOf<ProgramState<Kind>> State, tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    const auto& evaluate_do_arguments(RuleView<DoTag> rule, State state, const PlanningState& planning_state)
    {
        auto& denotations = m_do.denotations;
        denotations.clear();
        auto state_context = make_state_context(state, planning_state);
        for (auto argument : rule.arguments())
            denotations.push_back(evaluate<Kind>(argument, state_context));
        return denotations;
    }

    template<urd::ViewOf<ProgramState<Kind>> State, tyr::planning::StateBuilderViewConcept<Kind> PlanningState, typename Candidate>
    bool do_effects_match(RuleView<DoTag> rule, State state, const PlanningState& planning_state, const Candidate& target_state)
    {
        auto transition = urd::visit_view(state.module_state(),
                                          [&](const auto& activation)
                                          {
                                              return m_environment.make_transition_context(*m_task_context,
                                                                                           planning_state,
                                                                                           target_state,
                                                                                           activation.arguments(),
                                                                                           activation.registers(),
                                                                                           activation.registers());
                                          });
        return is_compatible_with<Kind>(rule, transition);
    }

    template<policy::EmitConcept<Step> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool expand(const PreparedRule<DoTag>& prepared, State state, const PlanningState& planning_state, const Emit& emit, const Stop& stop)
    {
        const auto rule = prepared.rule;
        if (!policy::rule_is_applicable(rule, state, planning_state, *m_task_context, m_environment))
            return true;
        const auto& denotations = evaluate_do_arguments(rule, state, planning_state);
        if (std::ranges::any_of(denotations, [](const auto& denotation) { return runir::kr::features::empty(denotation); }))
            return true;
        auto& search = *m_task_context->search_context;
        // Tyr reads a source from a node: one for every binding of this state.
        const auto planning_node = tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::node<Kind>(planning_state), &planning_state.context());
        const auto accept = [&](tyr::planning::ActionBindingView<Kind> binding) { return action_matches_do_arguments(rule, binding, denotations); };
        auto filter = tyr::planning::ActionBindingFilter<Kind> {};
        filter.action = prepared.action;
        // By reference: a std::function holds a reference inline, and so allocates nothing.
        filter.accept = std::ref(accept);
        filter.stop = std::ref(stop);
        // Each successor is generated from the enumeration's evaluation (a generator holds one at a time).
        const auto actions = search.successor_generator->applicable_actions(planning_node, filter);
        const auto visit = [&](tyr::planning::ActionBindingView<Kind> binding)
        {
            if (stop())
                return false;
            const auto candidate = m_storage.successor(actions, binding);
            m_environment.reset_target();
            if (!do_effects_match(rule, state, planning_state, candidate.state().unpack()))
                return true;
            if (stop())
                return false;
            const auto labeled =
                policy::LabeledNode<Kind, typename Storage::PlanningNode> { tyr::planning::intern(*search.task->repository(), binding, search.builder), candidate };
            auto step = planning_step(state, planning_state, labeled, prepared.variant, rule.target());
            return !step || emit(std::move(*step));
        };
        return search.successor_generator->for_each_applicable_action_binding(actions, std::ref(visit));
    }

    template<urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool matches(const PreparedRule<DoTag>& prepared,
                 State state,
                 const PlanningState& planning_state,
                 const tyr::planning::ApplicableActions<Kind>& /*actions*/,
                 const policy::LabeledNode<Kind, Candidate, Binding>& candidate)
    {
        const auto rule = prepared.rule;
        if (!policy::rule_is_applicable(rule, state, planning_state, *m_task_context, m_environment))
            return false;
        const auto& denotations = evaluate_do_arguments(rule, state, planning_state);
        return action_matches_do_arguments(rule, candidate.label(), denotations)
               && do_effects_match(rule, state, planning_state, candidate.node().state().unpack());
    }

    // Load rules: one successor per value of a feature, bound to a register.

    template<policy::EmitConcept<Step> Emit,
             policy::StopConcept Stop,
             ExecutionStateViewConcept<Storage> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool expand(const PreparedRule<LoadTag>& prepared, State state, const PlanningState& planning_state, const Emit& emit, const Stop& stop)
    {
        const auto rule = prepared.rule;
        if (!policy::rule_is_applicable(rule, state, planning_state, *m_task_context, m_environment))
            return true;
        auto state_context = make_state_context(state, planning_state);
        auto values = m_choose.bindings.make_unique();
        values->clear(runir::kr::features::arity(rule.feature()));
        values->assign(evaluate<Kind>(rule.feature(), state_context));
        auto registers = m_task_context->value_builder.relations().template checkout<runir::kr::features::ValueRow>();
        for (std::size_t position = 0; position < values->count; ++position)
        {
            if (stop())
                return false;
            const auto target_registers = urd::visit_view(state.module_state(),
                                                          [&](const auto& activation)
                                                          { return bound_registers<Kind>(rule, activation.registers(), values->at(position), *registers, m_storage); });
            if (!binding_effects_match(rule, state, planning_state, target_registers))
                continue;
            const auto histories = binding_histories(state, planning_state, target_registers);
            if (!histories)
                continue;
            auto target = urd::visit_view(state.module_state(),
                                          [&](const auto& activation)
                                          {
                                              return m_storage.store(planning_state,
                                                                     activation.mod(),
                                                                     rule.target(),
                                                                     target_registers,
                                                                     activation.arguments(),
                                                                     *histories,
                                                                     call_stack(state));
                                          });
            if (!emit(applied<Kind, Storage>(std::move(target), prepared.variant, m_task_context)))
                return false;
        }
        return true;
    }

    // Policy rules: matched on the planning successors of the shared batch (one transition each).

    template<urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool matches(const PreparedRule<PolicyTag>& prepared,
                 State state,
                 const PlanningState& planning_state,
                 const tyr::planning::ApplicableActions<Kind>& /*actions*/,
                 const policy::LabeledNode<Kind, Candidate, Binding>& candidate)
    {
        if (!policy::has_current_source<Kind>(prepared.rule, state))
            return false;
        auto transition = make_transition_context(state, planning_state, candidate);
        return is_compatible_with<Kind>(prepared.rule, transition);
    }

    /// Whether `prepared`'s rule matches `candidate`, generated with `actions` (the applicable actions of the planning
    /// node, an action rule checks the candidate's binding with); rules without a planning transition match none.
    template<typename Concrete,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool candidate_matches(const Concrete& prepared,
                           State state,
                           const PlanningState& planning_state,
                           const tyr::planning::ApplicableActions<Kind>& actions,
                           const policy::LabeledNode<Kind, Candidate, Binding>& candidate)
    {
        using Tag = typename Concrete::RuleTag;
        if constexpr (ActionSchemaRuleKind<Tag> || std::same_as<Tag, PolicyTag>)
            return matches(prepared, state, planning_state, actions, candidate);
        else
            return false;
    }

public:
    RuleEvaluators(runir::kr::TaskContextPtr<Kind> task_context, ProgramView program) :
        m_task_context(task_context ? std::move(task_context) : throw std::invalid_argument("RuleEvaluators requires a task context.")),
        m_program(program),
        m_storage(m_task_context, m_program),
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
                        m_rules.push_back(std::visit([&](auto concrete) -> Prepared { return prepare(concrete, rule); }, rule.variant()));
    }

    auto& storage() noexcept { return m_storage; }

    [[nodiscard]] const auto& storage() const noexcept { return m_storage; }

    auto& environment() noexcept { return m_environment; }

    template<ExecutionStateViewConcept<Storage> State, typename Emit, policy::StopConcept Stop, tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    bool for_each_successor(State state, const PlanningState& planning_state, const Emit& emit, const Stop& stop)
    {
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
                           [&]<typename Concrete>(const Concrete& prepared)
                           {
                               if constexpr (std::same_as<Concrete, PreparedRule<BacktrackTag>>)
                                   return expand(prepared, state, planning_state, emit_backtrack, stop);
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
                           [&]<typename Concrete>(const Concrete& prepared)
                           {
                               if constexpr (std::same_as<Concrete, PreparedRule<BacktrackTag>>)
                                   return true;
                               else if constexpr (std::same_as<Concrete, PreparedRule<PolicyTag>>)
                               {
                                   if (policy::rule_is_applicable(prepared.rule, state, planning_state, *m_task_context, m_environment))
                                       m_policy_rules.push_back(prepared);
                                   return true;
                               }
                               else
                                   return expand(prepared, state, planning_state, emit, stop);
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
            const auto candidate = m_storage.successor(actions, binding);
            const auto borrowed_candidate = policy::LabeledNode<Kind, typename Storage::PlanningNode, tyr::planning::ActionBindingView<Kind>> { binding, candidate };
            m_environment.reset_target();
            auto label = std::optional<tyr::formalism::ActionRowView> {};
            for (const auto& prepared : m_policy_rules)
            {
                if (stop())
                    return false;
                if (!matches(prepared, state, planning_state, actions, borrowed_candidate))
                    continue;
                if (stop())
                    return false;
                if (!label)
                    label = tyr::planning::intern(*m_task_context->search_context->task->repository(), binding, m_task_context->search_context->builder);
                const auto labeled = policy::LabeledNode<Kind, typename Storage::PlanningNode> { *label, candidate };
                auto step = planning_step(state, planning_state, labeled, prepared.variant, prepared.rule.target());
                if (step && !emit(std::move(*step)))
                    return false;
            }
            return true;
        };
        return generator.for_each_applicable_action_binding(actions, std::ref(visit));
    }

    template<urd::ViewOf<ProgramState<Kind>> State, tyr::planning::StateBuilderViewConcept<Kind> PlanningState, typename Candidate>
    std::optional<RuleVariantView> matching_rule(State state, const PlanningState& planning_state, const policy::LabeledNode<Kind, Candidate>& candidate)
    {
        for (const auto rule : source_rules(state))
        {
            const auto variant = rule.variant();
            if (std::holds_alternative<policy::RuleView<BacktrackTag>>(variant)
                && policy::rule_is_applicable(std::get<policy::RuleView<BacktrackTag>>(variant), state, planning_state, *m_task_context, m_environment))
                return std::nullopt;
        }
        // A candidate given from outside an enumeration: its binding is checked with an evaluation of its own.
        const auto& search = *m_task_context->search_context;
        const auto node = tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::node<Kind>(planning_state), &planning_state.context());
        const auto actions = search.successor_generator->applicable_actions(
            node,
            tyr::planning::ActionBindingFilter<Kind> { .action = tyr::formalism::action_of(candidate.label()), .accept = {}, .stop = {} });
        for (const auto rule : source_rules(state))
        {
            const auto matched = with_rule(rule,
                                           [&](const auto& prepared) -> std::optional<RuleVariantView>
                                           {
                                               if (candidate_matches(prepared, state, planning_state, actions, candidate))
                                                   return prepared.variant;
                                               return std::nullopt;
                                           });
            if (matched)
                return matched;
        }
        return std::nullopt;
    }

    template<ExecutionStateViewConcept<Storage> State, tyr::planning::StateBuilderViewConcept<Kind> PlanningState, typename Candidate>
    std::optional<Step>
    apply(State state, const PlanningState& planning_state, RuleVariantView rule, const std::optional<policy::LabeledNode<Kind, Candidate>>& candidate)
    {
        return with_rule(rule,
                         [&]<typename Concrete>(const Concrete& prepared) -> std::optional<Step>
                         {
                             using Tag = typename Concrete::RuleTag;
                             if constexpr (ActionSchemaRuleKind<Tag> || std::same_as<Tag, PolicyTag>)
                             {
                                 if (!candidate)
                                     return std::nullopt;
                                 const auto& search = *m_task_context->search_context;
                                 const auto node = tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::node<Kind>(planning_state), &planning_state.context());
                                 const auto actions = search.successor_generator->applicable_actions(
                                     node,
                                     tyr::planning::ActionBindingFilter<Kind> { .action = tyr::formalism::action_of(candidate->label()), .accept = {}, .stop = {} });
                                 if (!matches(prepared, state, planning_state, actions, *candidate))
                                     return std::nullopt;
                                 return planning_step(state, planning_state, *candidate, rule, prepared.rule.target());
                             }
                             else
                             {
                                 auto result = std::optional<Step> {};
                                 expand(
                                     prepared,
                                     state,
                                     planning_state,
                                     [&](auto expansion) -> bool
                                     {
                                         if constexpr (ChooseRuleView<RuleView<Tag>>)
                                             result = choice_step(prepared, state, planning_state, expansion);
                                         else
                                             result = std::move(expansion);
                                         return false;
                                     },
                                     [] { return false; });
                                 return result;
                             }
                         });
    }

    template<ExecutionStateViewConcept<Storage> State, tyr::planning::StateBuilderViewConcept<Kind> PlanningState>
    Step apply_choice(State state, const PlanningState& planning_state, const Choice& choice)
    {
        return with_rule(choice.rule(),
                         [&]<typename Concrete>(const Concrete& prepared) -> Step
                         {
                             if constexpr (std::same_as<Concrete, PreparedRule<ChooseTag>>)
                                 return choice_step(prepared, state, planning_state, choice);
                             else
                                 throw std::invalid_argument("Choice requires a choose rule.");
                         });
    }
};

}  // namespace runir::kr::policy::detail

#endif
