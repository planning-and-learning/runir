// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_DETAIL_PROOF_SEARCH_HPP_
#define RUNIR_KR_PS_BASE_DETAIL_PROOF_SEARCH_HPP_

#include "runir/kr/ps/base/detail/proof_graph.hpp"
#include "runir/kr/ps/base/detail/search_node.hpp"
#include "runir/kr/ps/base/detail/successor_expander_impl.hpp"
#include "runir/kr/ps/base/repository.hpp"
#include "runir/kr/ps/base/sketch_executor_decl.hpp"
#include "runir/kr/ps/detail/search_space.hpp"
#include "runir/kr/ps/unsolvability.hpp"
#include "runir/kr/task_context.hpp"

#include <optional>
#include <tyr/planning/strategies/goal.hpp>
#include <tyr/planning/successors/successor_generator.hpp>
#include <urd/repr/queues/queue.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>
#include <yggdrasil/core/chrono.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::kr::ps::base
{
namespace detail
{

/// Traverse permitted successors in depth-first order, expanding each reached state once.
/// Report the first visited goal in ordinary execution; universal execution visits every permitted continuation.
template<tyr::TaskKind Kind, UnsolvabilityConcept<Kind> Unsolvability>
ProofStatus depth_first_search(runir::kr::TaskContext<Kind>& task_context,
                               SuccessorExpander<Kind>& expander,
                               const tyr::planning::StateView<Kind>& initial,
                               const SketchSearchOptions<Kind>& options,
                               Unsolvability& classifier,
                               SearchNodes<Kind>& nodes,
                               urd::Store<urd::sequence<Predecessor<Kind>>>& predecessors,
                               SketchSearchStatistics& statistics,
                               std::optional<tyr::planning::StateView<Kind>>& goal)
{
    const auto& search_context = *task_context.search_context;
    auto num_reached = static_cast<std::size_t>(0);
    auto goal_strategy = tyr::planning::ConjunctiveGoalStrategy<Kind>(search_context.axiom_evaluator);
    const auto initial_state = initial.unpack();
    const auto static_goal_satisfied = goal_strategy.is_static_goal_satisfied(*search_context.task);
    const auto stopwatch = options.max_time ? std::optional<ygg::CountdownWatch>(*options.max_time) : std::nullopt;

    const auto out_of_time = [&]() { return stopwatch && stopwatch->has_finished(); };

    const auto is_goal = [&](const tyr::planning::SharedStateBuilderView<Kind>& state)
    { return static_goal_satisfied && goal_strategy.is_dynamic_goal_satisfied(initial_state, state); };

    const auto get_or_create_state = [&](const tyr::planning::SharedStateBuilderView<Kind>& state) -> std::optional<bool>
    {
        const auto found = nodes.find(state.pack().index());
        if ((num_reached > 0 && state == initial_state) || (found != nodes.end() && found->second.parent_state))
            return false;
        if (num_reached >= options.max_num_states)
            return std::nullopt;
        auto& node = detail::get_or_create_search_node(state.pack(), nodes);
        ++num_reached;
        node.is_goal = is_goal(state);
        node.is_unsolvable = !node.is_goal && classifier.is_unsolvable(state);
        return true;
    };

    const auto admitted = get_or_create_state(initial_state);
    if (!admitted)
        return ProofStatus::OUT_OF_STATES;
    auto open = urd::Store<urd::queue<tyr::planning::StateView<Kind>>, urd::lifo> {};
    open.push(initial);

    while (!open.empty())
    {
        if (out_of_time())
            return ProofStatus::OUT_OF_TIME;

        const auto source = std::move(open.top());
        open.pop();
        auto& source_node = detail::get_or_create_search_node(source, nodes);
        if (source_node.is_goal)
        {
            if (!options.universal)
            {
                goal = source;
                return ProofStatus::SUCCESS;
            }
            continue;
        }
        if (source_node.is_unsolvable)
        {
            source_node.is_deadend = true;
            continue;
        }

        ++statistics.num_expanded;
        const auto state = source.unpack();
        auto expansion_status = ProofStatus::SUCCESS;
        bool is_open = true;
        const auto accept_successor =
            [&](const tyr::planning::OwnedSuccessorBuilderView<tyr::DeterministicTag, Kind>& successor, tyr::formalism::ActionRowView binding, RuleView rule)
        {
            if (out_of_time())
            {
                expansion_status = ProofStatus::OUT_OF_TIME;
                return false;
            }
            const auto target_result = get_or_create_state(successor.node().state().unpack());
            if (!target_result)
            {
                expansion_status = ProofStatus::OUT_OF_STATES;
                return false;
            }
            const auto target = successor.node().state().unpack().pack();
            predecessors.push_back({ source, target, binding, rule });
            if (*target_result)
            {
                auto& target_node = detail::get_or_create_search_node(target, nodes);
                target_node.parent_state = source;
                target_node.action = binding;
                open.push(target);
            }
            is_open = false;
            return options.universal;
        };

        expander.for_each_successor(state, statistics, accept_successor, out_of_time);
        if (expansion_status != ProofStatus::SUCCESS)
            return expansion_status;
        if (out_of_time())
            return ProofStatus::OUT_OF_TIME;
        source_node.is_open = is_open;
    }

    return ProofStatus::SUCCESS;
}

/// Own the search lifetime, then construct its graph and optional execution plan.
template<tyr::TaskKind Kind, UnsolvabilityConcept<Kind> Unsolvability>
auto find_solution(const runir::kr::TaskContextPtr<Kind>& task_context_owner,
                   SketchView sketch,
                   const SketchSearchOptions<Kind>& options,
                   Unsolvability& classifier) -> SketchProofResults<Kind>
{
    auto& task_context = *task_context_owner;
    const auto& search_context = *task_context.search_context;
    auto expander = SuccessorExpander<Kind>(task_context, sketch);
    const auto initial_node = search_context.state_repository->initial_node(*search_context.axiom_evaluator);
    auto initial_state = initial_node.state().unpack().pack();
    auto nodes = SearchNodes<Kind> {};
    auto predecessors = urd::Store<urd::sequence<Predecessor<Kind>>> {};
    auto statistics = SketchSearchStatistics {};
    auto goal = std::optional<tyr::planning::StateView<Kind>> {};

    const auto status = depth_first_search(task_context, expander, initial_state, options, classifier, nodes, predecessors, statistics, goal);

    auto result = SketchProofResults<Kind> {};
    result.task_context_owner = task_context_owner;
    result.status = status;
    result.statistics = statistics;
    // Nodes remain empty only when the state limit prevents admitting the initial state.
    build_proof_graph<Kind>(result, nodes, predecessors, nodes.empty() ? std::nullopt : std::optional(initial_state));
    if (result.status == ProofStatus::SUCCESS && (!result.deadend_states.empty() || !result.open_states.empty() || !result.cycle.empty()))
        result.status = ProofStatus::FAILURE;
    if (goal && result.is_successful())
        result.plan = runir::kr::ps::detail::extract_total_ordered_plan<Kind>(
            nodes.at(goal->index()),
            [&](const auto& node) { return node.parent_state ? &nodes.at(node.parent_state->index()) : nullptr; },
            initial_node,
            task_context);
    return result;
}

}  // namespace detail

template<tyr::TaskKind Kind>
auto find_solution(const runir::kr::TaskContextPtr<Kind>& task_context_owner, SketchView sketch, const SketchSearchOptions<Kind>& options)
    -> SketchProofResults<Kind>
{
    // Retain the task until the classifier's caches are destroyed, including on exceptions.
    if (options.classifier)
    {
        auto classifier = ClassifierUnsolvability<Kind>(*task_context_owner, *options.classifier);
        return detail::find_solution(task_context_owner, sketch, options, classifier);
    }
    auto classifier = NoUnsolvability<Kind> {};
    return detail::find_solution(task_context_owner, sketch, options, classifier);
}

}  // namespace runir::kr::ps::base

#endif
