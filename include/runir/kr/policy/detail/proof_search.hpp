// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DETAIL_PROOF_SEARCH_HPP_
#define RUNIR_KR_POLICY_DETAIL_PROOF_SEARCH_HPP_

#include "runir/kr/policy/detail/search_space.hpp"
#include "runir/kr/policy/detail/proof_graph.hpp"
#include "runir/kr/policy/detail/search_node.hpp"
#include "runir/kr/policy/detail/search_path.hpp"
#include "runir/kr/policy/detail/search_storage.hpp"
#include "runir/kr/policy/detail/successor_expander_impl.hpp"
#include "runir/kr/policy/dl/structural_termination.hpp"
#include "runir/kr/policy/program_executor_decl.hpp"
#include "runir/kr/policy/unsolvability.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <tyr/planning/strategies/goal.hpp>
#include <tyr/planning/successors/successor_generator.hpp>
#include <urd/config.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>
#include <yggdrasil/core/chrono.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::kr::policy
{
namespace detail
{

/// Evaluate terminating executions in postorder. The storage policy controls state
/// admission, memoization and graph retention; AND/OR traversal is identical in every mode.
template<tyr::TaskKind Kind,
         ExecutionStorageConcept<Kind> ExecutionStorage,
         runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
         policy::UnsolvabilityConcept<Kind> Unsolvability>
policy::ProofStatus depth_first_search(SuccessorExpander<Kind, ExecutionStorage, EvaluationPolicy>& expander,
                               const tyr::planning::SharedStateBuilderView<Kind>& initial_state,
                               const StorageStoredState<ExecutionStorage>& initial,
                               const ProgramSearchOptions<Kind>& options,
                               Unsolvability& classifier,
                               SearchStorage<Kind>& storage,
                               ProgramSearchStatistics& statistics,
                               urd::Store<urd::slots<SearchPath<Kind, ExecutionStorage>>>& path_pool,
                               std::shared_ptr<SearchPath<Kind, ExecutionStorage>>& first_goal,
                               std::shared_ptr<SearchPath<Kind, ExecutionStorage>>& witness)
{
    using Step = policy::ProgramStep<Kind, StorageStoredState<ExecutionStorage>>;
    using PathPtr = std::shared_ptr<SearchPath<Kind, ExecutionStorage>>;

    struct Frame
    {
        PathPtr path;
        std::size_t successors_begin = 0;
        std::size_t choices_begin = 0;
        std::optional<ProgramStateView<Kind>> memo_state;
        bool choice_child = false;
        bool succeeded = true;
    };

    const auto& task_context = expander.task_context();
    auto& search = *task_context->search_context;
    const bool and_backtracking = options.and_backtracking && !options.universal;
    const auto stopwatch = options.max_time ? std::optional<ygg::CountdownWatch>(*options.max_time) : std::nullopt;
    auto goal_strategy = tyr::planning::ConjunctiveGoalStrategy<Kind>(search.axiom_evaluator);
    const bool static_goal = goal_strategy.is_static_goal_satisfied(*search.task);
    auto stack = urd::Store<urd::sequence<Frame>> {};
    // Each successor with its retained state (StateMemorization::ALL).
    auto successors = urd::Store<urd::sequence<std::pair<Step, std::optional<ProgramStateView<Kind>>>>> {};
    auto choices = urd::Store<urd::sequence<std::variant<Choice<runir::kr::dl::ConceptTag>, Choice<runir::kr::dl::RoleTag>>>> {};
    auto status = policy::ProofStatus::SUCCESS;
    auto first_failure = PathPtr {};
    auto next = PathPtr {};
    auto completed = std::optional<bool> {};
    const auto out_of_time = [&] { return stopwatch && stopwatch->has_finished(); };
    const auto classify = [&](urd::ViewOf<ProgramState<Kind>> auto state)
    {
        const auto planning = planning_state(state);
        const bool goal = static_goal && goal_strategy.is_dynamic_goal_satisfied(initial_state, planning);
        return std::pair(goal, !goal && classifier.is_unsolvable(planning));
    };
    const auto retain = [&](const StorageStoredState<ExecutionStorage>& state)
    { return storage.retained([&] { return expander.materialize(expander.view(state)); }); };
    const auto record_transition =
        [&](std::optional<ProgramStateView<Kind>> source, const Step& step, std::optional<ProgramStateView<Kind>> target, std::size_t choice_width)
    {
        const auto& transition = step.state_transition;
        const auto action = transition ? std::optional(transition->action) : std::nullopt;
        return storage.record_transition(source, target, expander.view(step.target), action, step.rule, choice_width, classify);
    };
    const auto make_path = [&](StorageStoredState<ExecutionStorage> state,
                               std::optional<ProgramStateView<Kind>> retained,
                               PathPtr parent,
                               std::optional<urd::data<datasets::StateGraphEdgeLabel>> transition,
                               std::optional<RuleVariantView> rule,
                               std::size_t choice_width)
    {
        const auto depth = parent ? parent->choice_depth + static_cast<ygg::uint_t>(choice_width > 1) : 0;
        const auto width = parent ? std::max(parent->choice_width, choice_width) : 0;
        auto path = path_pool.make_shared();
        path->initialize(std::move(state), retained, std::move(parent), transition, rule, depth, width);
        return path;
    };
    const auto initial_retained = retain(initial);
    if (storage.admit(initial_retained, expander.view(initial), classify))
        next = make_path(initial, initial_retained, {}, {}, {}, 0);
    else
        status = policy::ProofStatus::OUT_OF_STATES;

    while (next || !stack.empty())
    {
        witness = next ? next : stack.back().path;
        if (out_of_time())
        {
            status = policy::ProofStatus::OUT_OF_TIME;
            break;
        }
        if (next)
        {
            auto path = std::exchange(next, PathPtr {});
            URD_ASSUME(path->state.has_value());
            const auto state = expander.view(*path->state);
            // Interned states compare by index; NONE and CHOICE intern their path states for it.
            // ponytail: O(depth) walk per expansion, paid only with throw_on_cycle; a set of path states if it matters.
            if (options.throw_on_cycle)
            {
                const auto interned = expander.materialize(state);
                for (auto ancestor = path->parent.get(); ancestor; ancestor = ancestor->parent.get())
                    if (expander.materialize(expander.view(*ancestor->state)) == interned)
                        throw std::runtime_error("policy find_solution reached a state on its current path: the program has a cycle.");
            }
            const auto memo_state = path->retained;
            if (memo_state)
            {
                if (const auto cached = storage.completed(*memo_state))
                {
                    completed = cached;
                    continue;
                }
                storage.memorize(*memo_state);
            }
            std::tie(path->is_goal, path->is_unsolvable) = storage.classify(path->retained, state, classify);
            if (path->is_goal || path->is_unsolvable)
            {
                if (path->is_goal && !first_goal)
                    first_goal = path;
                path->is_deadend = path->is_unsolvable;
                if (path->is_unsolvable && !first_failure)
                    first_failure = path;
                storage.record_flags(path->retained, *path);
                if (memo_state)
                    storage.complete(*memo_state, path->is_goal);
                completed = path->is_goal;
                continue;
            }
            ++statistics.num_expanded;
            auto frame = Frame { std::move(path), successors.size(), choices.size(), memo_state };
            frame.succeeded = !and_backtracking;
            auto limit = std::optional<policy::ProofStatus> {};
            expander.for_each_successor(
                state,
                statistics,
                [&]<typename Expansion>(Expansion expansion)
                {
                    if (out_of_time())
                    {
                        limit = policy::ProofStatus::OUT_OF_TIME;
                        return false;
                    }
                    if constexpr (std::same_as<Expansion, Step>)
                    {
                        if (expansion.status == policy::ProgramOutcome::APPLIED || expansion.status == policy::ProgramOutcome::RESTORED_CALLER)
                        {
                            const auto target = retain(expansion.target);
                            if (!record_transition(frame.path->retained, expansion, target, 0))
                                limit = policy::ProofStatus::OUT_OF_STATES;
                            else
                                successors.emplace_back(std::move(expansion), target);
                        }
                        else
                        {
                            if (expansion.status == policy::ProgramOutcome::FAILURE)
                                frame.path->is_deadend = true;
                            else
                                frame.path->is_open = true;
                            frame.succeeded = false;
                            if (!first_failure)
                                first_failure = frame.path;
                        }
                    }
                    else
                    {
                        if (!frame.memo_state)
                        {
                            frame.memo_state = storage.choice_memo_state([&] { return expander.materialize(state); });
                            if (frame.memo_state)
                            {
                                if (const auto cached = storage.completed(*frame.memo_state))
                                {
                                    completed = cached;
                                    return false;
                                }
                                storage.memorize(*frame.memo_state);
                            }
                        }
                        if (expansion.exhausted())
                        {
                            frame.path->is_deadend = true;
                            if (!first_failure)
                                first_failure = frame.path;
                        }
                        choices.emplace_back(std::move(expansion));
                    }
                    return !limit && (options.universal || and_backtracking);
                },
                out_of_time);
            storage.record_flags(frame.path->retained, *frame.path);
            if (out_of_time() && !limit)
                limit = policy::ProofStatus::OUT_OF_TIME;
            if (limit)
            {
                status = *limit;
                break;
            }
            if (completed)
            {
                // A choice-source memo covers every obligation, including ordinary
                // successors emitted before the first Choose revealed its identity.
                successors.erase(successors.begin() + frame.successors_begin, successors.end());
                choices.erase(choices.begin() + frame.choices_begin, choices.end());
                continue;
            }
            stack.push_back(std::move(frame));
            continue;
        }

        auto& frame = stack.back();
        URD_ASSUME(frame.path->state.has_value());
        const auto state = expander.view(*frame.path->state);
        if (completed)
        {
            if (and_backtracking && *completed)
            {
                frame.succeeded = true;
                frame.path->is_deadend = false;
                frame.path->is_open = false;
                storage.record_flags(frame.path->retained, *frame.path);
                successors.erase(successors.begin() + frame.successors_begin, successors.end());
                choices.erase(choices.begin() + frame.choices_begin, choices.end());
            }
            else if (frame.choice_child)
            {
                if (*completed)
                    choices.pop_back();
                else
                    ++statistics.num_backtracks;
            }
            else
                frame.succeeded &= *completed;
            completed.reset();
        }

        // Each frame owns a suffix of the shared buffers. Children append above pending
        // siblings and consume their suffix before returning; only offsets survive descent.
        if (successors.size() != frame.successors_begin)
        {
            auto [step, target] = std::move(successors.back());
            successors.pop_back();
            frame.choice_child = false;
            next = make_path(step.target, target, frame.path, step.state_transition, step.rule, 0);
            continue;
        }
        if (choices.size() != frame.choices_begin)
        {
            auto step = std::optional<Step> {};
            std::size_t choice_width = 0;
            std::visit(
                [&](auto& choice)
                {
                    if (!choice.exhausted())
                    {
                        choice_width = choice.count();
                        step = expander.apply_choice(state, choice, statistics);
                        choice.advance();
                    }
                },
                choices.back());
            if (!step)
            {
                frame.succeeded = false;
                choices.pop_back();
                continue;
            }
            const auto target = retain(step->target);
            if (!record_transition(frame.path->retained, *step, target, choice_width))
            {
                status = policy::ProofStatus::OUT_OF_STATES;
                break;
            }
            frame.choice_child = true;
            next = make_path(step->target, target, frame.path, step->state_transition, step->rule, choice_width);
            continue;
        }
        if (frame.memo_state)
            storage.complete(*frame.memo_state, frame.succeeded);
        completed = frame.succeeded;
        stack.pop_back();
    }
    if (completed && stack.empty())
    {
        status = *completed ? policy::ProofStatus::SUCCESS : policy::ProofStatus::FAILURE;
        witness = *completed ? first_goal : first_failure;
    }
    return status;
}

/// Own the search lifetime, then construct its graph and optional execution plan.
/// `options.start_state` replaces the initial program state; such searches return no plan.
template<tyr::TaskKind Kind,
         ExecutionStorageConcept<Kind> ExecutionStorage,
         runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
         policy::UnsolvabilityConcept<Kind> Unsolvability>
ProgramProofResults<Kind> find_solution(SuccessorExpander<Kind, ExecutionStorage, EvaluationPolicy>& expander,
                                        SearchStorage<Kind>& storage,
                                        const ProgramSearchOptions<Kind>& options,
                                        Unsolvability& classifier)
{
    const auto& task_context = expander.task_context();
    auto& search = *task_context->search_context;
    // Goals with dynamic parts are judged relative to the task's initial state, also when continuing from a start state.
    const auto initial_node = search.state_repository->initial_node(*search.axiom_evaluator);
    const auto start = options.start_state;
    const auto initial = start ? expander.start_state(*start) : expander.initial_state(initial_node.state().unpack());
    using PathPtr = std::shared_ptr<SearchPath<Kind, ExecutionStorage>>;
    auto statistics = ProgramSearchStatistics {};
    auto path_pool = urd::Store<urd::slots<SearchPath<Kind, ExecutionStorage>>> {};
    auto first_goal = PathPtr {};
    auto witness = PathPtr {};
    const auto status =
        depth_first_search<Kind>(expander, initial_node.state().unpack(), initial, options, classifier, storage, statistics, path_pool, first_goal, witness);

    auto result = ProgramProofResults<Kind> {};
    result.task_context_owner = task_context;
    result.status = status;
    result.statistics = statistics;
    if (storage.memorization != StateMemorization::ALL)
    {
        storage.memo.clear();
        build_witness_graph(result, expander, witness);
        if (status == policy::ProofStatus::SUCCESS && first_goal)
        {
            result.statistics.choice_depth = first_goal->choice_depth;
            result.statistics.choice_width = first_goal->choice_width;
            if (!options.universal && !start)
            {
                auto actions = urd::Store<urd::sequence<tyr::formalism::ActionRowView>> {};
                for (auto path = first_goal; path; path = path->parent)
                    if (path->transition)
                        actions.push_back(path->transition->action);
                std::ranges::reverse(actions);
                auto environment =
                    tyr::planning::Environment<tyr::DeterministicTag, Kind>(search.successor_generator, search.state_repository, search.axiom_evaluator);
                result.plan =
                    tyr::planning::OwnedPlanBuilderView<tyr::DeterministicTag, Kind>(tyr::planning::replay_plan<Kind>(environment, initial_node, actions),
                                                                                     search.state_repository.get());
            }
        }
    }
    else
    {
        const auto initial_retained = storage.num_reached ? std::optional(expander.materialize(expander.view(initial))) : std::nullopt;
        build_proof_graph(result, storage.nodes, storage.predecessors, initial_retained);
        if (status == policy::ProofStatus::SUCCESS && first_goal)
        {
            URD_ASSUME(first_goal->retained.has_value());
            const auto goal = *first_goal->retained;
            result.statistics.choice_depth = storage.node(goal).choice_depth;
            result.statistics.choice_width = storage.node(goal).choice_width;
            if (!options.universal && !start)
                result.plan = runir::kr::policy::detail::extract_total_ordered_plan<Kind>(
                    storage.nodes.at(goal.index()),
                    [&](const auto& node) { return node.parent_state ? &storage.nodes.at(node.parent_state->index()) : nullptr; },
                    initial_node,
                    *task_context);
        }
    }
    return result;
}

/// One search with the features evaluated by EvaluationPolicy, in the rules and in the classifier: a transient
/// expander, whatever the memorization mode (ALL interns what it retains).
template<tyr::TaskKind Kind, runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy>
ProgramProofResults<Kind> find_solution(runir::kr::TaskContextPtr<Kind> task_context_owner, ProgramView program, const ProgramSearchOptions<Kind>& options)
{
    auto expander = SuccessorExpander<Kind, TransientExecutionStorage<Kind>, EvaluationPolicy>(task_context_owner, program);
    auto storage = SearchStorage<Kind>(options);
    if (options.classifier)
    {
        auto classifier = policy::ClassifierUnsolvability<Kind, EvaluationPolicy>(*task_context_owner, *options.classifier);
        return find_solution<Kind>(expander, storage, options, classifier);
    }
    auto classifier = policy::NoUnsolvability<Kind> {};
    return find_solution<Kind>(expander, storage, options, classifier);
}

}  // namespace detail

template<tyr::TaskKind Kind>
auto find_solution(runir::kr::TaskContextPtr<Kind> task_context_owner, ProgramView program, const ProgramSearchOptions<Kind>& options)
    -> ProgramProofResults<Kind>
{
    if (!options.throw_on_cycle && !dl::structural_termination(program).is_terminating())
        throw std::invalid_argument("policy find_solution requires a structurally terminating program.");

    switch (options.evaluation)
    {
        case FeatureEvaluation::FULL:
            return detail::find_solution<Kind, runir::kr::dl::semantics::FullEvaluationPolicy<Kind>>(task_context_owner, program, options);
        case FeatureEvaluation::DELTA:
            return detail::find_solution<Kind, runir::kr::dl::semantics::DeltaEvaluationPolicy<Kind>>(task_context_owner, program, options);
    }
    throw std::invalid_argument("Invalid policy feature evaluation.");
}

}  // namespace runir::kr::policy

#endif
