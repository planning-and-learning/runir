// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_ICP_DETAIL_RULE_EVALUATORS_HPP_
#define RUNIR_KR_PS_ICP_DETAIL_RULE_EVALUATORS_HPP_

#include "runir/kr/ps/labeled_node.hpp"
#include "runir/kr/ps/icp/detail/rule_evaluation/crule.hpp"
#include "runir/kr/ps/icp/detail/rule_evaluation/load.hpp"
#include "runir/kr/ps/rule_evaluator_concepts.hpp"

#include <algorithm>
#include <functional>
#include <span>
#include <stdexcept>
#include <tyr/planning/axioms/axiom_evaluator.hpp>
#include <tyr/planning/environments/deterministic/successors/successor_builder.hpp>
#include <tyr/planning/nodes/node_view.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/successors/successor_generator.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace runir::kr::ps::icp::detail
{

/// Prepared rule occurrences in module order, with one shared evaluation workspace.
template<tyr::TaskKind Kind, runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy = runir::kr::dl::semantics::DefaultEvaluationPolicy<Kind>>
class RuleEvaluators
{
    using CruleEvaluator = RuleEvaluator<Kind, CruleTag>;
    using Evaluator =
        std::variant<RuleEvaluator<Kind, LoadTag<runir::kr::dl::ConceptTag>>, RuleEvaluator<Kind, LoadTag<runir::kr::dl::RoleTag>>, CruleEvaluator>;
    using Action = tyr::formalism::ActionVariantView<tyr::LiftedTag>;

    struct ActionRules
    {
        Action action;
        urd::Store<urd::sequence<CruleEvaluator>> rules;
    };

    RuleEvaluationWorkspace<Kind, EvaluationPolicy> m_workspace;
    urd::Store<urd::sequence<Evaluator>> m_evaluators;
    // Groups retain their inner capacities even when fewer actions are enabled.
    urd::Store<urd::sequence<ActionRules>> m_enabled;
    urd::Store<urd::sequence<CruleEvaluator>> m_matching;

    template<EmitConcept<ProgramStep<IcpFamilyTag, Kind>> Emit, StopConcept Stop>
    bool emit_crules(runir::kr::ps::RuleEvaluationContext<IcpFamilyTag, Kind, void, tyr::planning::SharedStateBuilderView<Kind>, EvaluationPolicy>& context,
                     Action action,
                     std::span<const CruleEvaluator> rules,
                     ProgramStateView<Kind> source,
                     const Emit& emit,
                     const Stop& stop)
    {
        auto& search = *task_context()->search_context;
        auto& environment = m_workspace.environment();
        auto source_context = context.make_dl_context(source);
        // Tyr reads a source from a node: one for every binding of this state.
        const auto source_node = tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::node<Kind>(context.planning_state), &context.planning_state.context());
        auto filter = tyr::planning::ActionBindingFilter<Kind> {};
        filter.action = action;
        // Each successor is generated from the enumeration's evaluation (a generator holds one at a time).
        const auto actions = search.successor_generator->applicable_actions(source_node, filter);
        const auto visit = [&](tyr::planning::ActionBindingView<Kind> binding)
        {
            if (stop())
                return false;
            m_matching.clear();
            for (const auto& evaluator : rules)
                if (evaluator.xconditions_match(source_context, source, binding))
                    m_matching.push_back(evaluator);
            if (m_matching.empty())
                return true;
            // The successor, closed under the axioms unless a state of its identity is registered already, registered
            // (its label not: a node keeps none).
            auto& repository = *search.state_repository;
            auto generated = tyr::planning::SuccessorBuilder<tyr::DeterministicTag, Kind> {};
            auto reached = repository.state_builder();
            reached->parent = actions.node().state().unpack();
            urd::builder_of(generated.node, repository.builders()).state = std::move(reached);
            if (!search.successor_generator->generate_successor(actions, binding, repository, generated))
                throw std::invalid_argument("successor: the binding's transition cannot happen in the node's state.");
            repository.find(generated);
            search.axiom_evaluator->extend(generated, repository);
            if (auto& registered = tyr::planning::state_of(generated); registered.index.is_none())
                repository.insert(registered);
            const auto node = tyr::planning::OwnedNodeBuilderView<Kind>(std::exchange(urd::built(generated.node), {}), &repository);
            const auto candidate =
                LabeledNode<Kind, tyr::planning::OwnedNodeBuilderView<Kind>, tyr::planning::ActionBindingView<Kind>> { binding,
                                                                                                                                                  node };
            environment.reset_target();
            auto transition = context.make_dl_transition_context(source, candidate);
            auto histories = std::optional<HistoriesView> {};
            auto label = std::optional<tyr::formalism::ActionRowView> {};
            for (const auto& evaluator : m_matching)
            {
                if (stop())
                    return false;
                if (!evaluator.matches(context, source, candidate))
                    continue;
                if (!histories)
                {
                    histories = m_workspace.update_histories(source, transition, binding, stop);
                    if (!histories)
                        return !stop();
                }
                if (stop())
                    return false;
                if (!label)
                    label = tyr::planning::intern<Kind>(*search.task->repository(), binding, search.builder);
                const auto labeled = LabeledNode<Kind> { *label, candidate.node() };
                if (!emit(evaluator.apply(m_workspace, source, labeled, *histories)))
                    return false;
            }
            return true;
        };
        return search.successor_generator->for_each_applicable_action_binding(actions, std::ref(visit));
    }

public:
    RuleEvaluators(TaskContextPtr<Kind> task, ProgramView program) : m_workspace(std::move(task), program)
    {
        for (const auto transition : program.entry_mod().memory_transitions())
            for (const auto variant : transition)
                m_evaluators.push_back(std::visit([&]<RuleKind Tag>(RuleView<Tag> rule) -> Evaluator
                                                  { return RuleEvaluator<Kind, Tag>(*task_context(), rule, variant); },
                                                  variant.variant()));
        m_matching.reserve(m_evaluators.size());
        m_enabled.reserve(m_evaluators.size());
    }

    [[nodiscard]] const auto& task_context() const noexcept { return m_workspace.task_context(); }

    [[nodiscard]] auto program() const noexcept { return m_workspace.program(); }

    auto initial_state(tyr::planning::StateBuilderView<Kind> state) { return m_workspace.initial_state(state); }

    /// Callbacks borrow shared scratch and must not reenter the evaluators or planning generator.
    template<EmitConcept<ProgramStep<IcpFamilyTag, Kind>> Emit, StopConcept Stop>
    bool for_each_successor(ProgramStateView<Kind> state, const Emit& emit, const Stop& stop, bool grouped)
    {
        if (stop())
            return false;
        auto& environment = m_workspace.environment();
        environment.reset_source();
        auto source_context = environment.make_dl_context(state);
        auto context =
            runir::kr::ps::RuleEvaluationContext<IcpFamilyTag, Kind, void, tyr::planning::SharedStateBuilderView<Kind>, EvaluationPolicy> { &m_workspace,
                                                                                                                                            state.state() };
        bool emitted = false;
        const auto output = [&](ProgramStep<IcpFamilyTag, Kind>&& step)
        {
            emitted = true;
            return emit(std::move(step));
        };
        std::size_t num_enabled = 0;
        const auto memory = state.memory_state();
        for (const auto& rule : m_evaluators)
        {
            const auto exhausted = std::visit(
                [&]<typename Concrete>(const Concrete& evaluator)
                {
                    if (evaluator.rule().source() != memory)
                        return true;
                    if (stop())
                        return false;
                    if constexpr (std::same_as<Concrete, CruleEvaluator>)
                    {
                        if (!evaluator.is_applicable(source_context))
                            return true;
                        const auto action = evaluator.get_action();
                        if (!grouped)
                            return emit_crules(context, action, std::span<const CruleEvaluator>(&evaluator, 1), state, output, stop);
                        auto group =
                            std::find_if(m_enabled.begin(), m_enabled.begin() + num_enabled, [&](const auto& entry) { return entry.action == action; });
                        if (group == m_enabled.begin() + num_enabled)
                        {
                            if (num_enabled == m_enabled.size())
                                m_enabled.push_back({ action, {} });
                            group = m_enabled.begin() + num_enabled++;
                            group->action = action;
                            group->rules.clear();
                        }
                        group->rules.push_back(evaluator);
                        return true;
                    }
                    else
                        return evaluator.emit(context, state, output, stop);
                },
                rule);
            if (!exhausted)
                return false;
        }
        for (std::size_t i = 0; i < num_enabled; ++i)
            if (!emit_crules(context, m_enabled[i].action, m_enabled[i].rules, state, output, stop))
                return false;
        if (stop())
            return false;
        return emitted || output(ProgramStep<IcpFamilyTag, Kind>(ProgramOutcome::NO_APPLICABLE_ACTION, state, task_context()));
    }
};

}  // namespace runir::kr::ps::icp::detail

#endif
