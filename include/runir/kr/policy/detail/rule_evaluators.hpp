// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DETAIL_RULE_EVALUATORS_HPP_
#define RUNIR_KR_POLICY_DETAIL_RULE_EVALUATORS_HPP_

#include "runir/kr/policy/compatibility.hpp"
#include "runir/kr/policy/detail/execution_step.hpp"
#include "runir/kr/policy/detail/rule_evaluation/action.hpp"
#include "runir/kr/policy/detail/rule_evaluation/backtrack.hpp"
#include "runir/kr/policy/detail/rule_evaluation/call.hpp"
#include "runir/kr/policy/detail/rule_evaluation/choose.hpp"
#include "runir/kr/policy/detail/rule_evaluation/context.hpp"
#include "runir/kr/policy/detail/rule_evaluation/control.hpp"
#include "runir/kr/policy/detail/rule_evaluation/crule.hpp"
#include "runir/kr/policy/detail/rule_evaluation/do.hpp"
#include "runir/kr/policy/detail/rule_evaluation/load.hpp"
#include "runir/kr/policy/detail/rule_evaluation/policy.hpp"
#include "runir/kr/policy/evaluation_environment.hpp"
#include "runir/kr/policy/execution_storage.hpp"
#include "runir/kr/policy/program_view.hpp"
#include "runir/kr/policy/labeled_node.hpp"
#include "runir/kr/policy/rule_evaluator_concepts.hpp"
#include "runir/kr/task_context.hpp"
#include "tyr/formalism/planning/environment_actions.hpp"

#include <algorithm>
#include <boost/mp11.hpp>
#include <concepts>
#include <functional>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <tyr/planning/environments/deterministic/successors/successor_view.hpp>
#include <tyr/planning/nodes/node_view.hpp>
#include <urd/repr/maps/index_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>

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
