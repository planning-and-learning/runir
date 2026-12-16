// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_PROGRAM_EXECUTOR_DATA_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_PROGRAM_EXECUTOR_DATA_HPP_

#include "runir/datasets/graph_types.hpp"
#include "runir/kr/declarations.hpp"
#include "runir/kr/policy/semantics/execution_view.hpp"
#include "runir/kr/policy/semantics/program_proof_graph.hpp"
#include "runir/kr/policy/semantics/proof_status.hpp"
#include "runir/kr/classifier/syntax/classifier_view.hpp"
#include "runir/kr/classifier/declarations.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/environments/deterministic/plans/plan_view.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::policy
{

/// Search-state memorization, independent of materializing the returned witness path.
enum class StateMemorization : std::uint8_t
{
    NONE,    ///< Do not memoize completed program states.
    CHOICE,  ///< Intern and memoize sources of admitted Choose obligations, including singleton and empty choices.
    ALL,     ///< Memoize every program state and retain the full explored graph.
};

/// How a search evaluates features (in its rules and its classifier).
enum class FeatureEvaluation : std::uint8_t
{
    FULL,   ///< In each state, memoized in interned evaluation contexts.
    DELTA,  ///< Incrementally: from the previous state's results, by the differences between the states.
};

template<tyr::TaskKind Kind>
struct ProgramSearchOptions
{
    /// Optional start: an interned program state of this task and program, e.g. a proof graph vertex, instead of the initial
    /// program state. Dynamic goals are still judged relative to the task's initial state; such searches return no plan.
    std::optional<ProgramStateView<Kind>> start_state = std::nullopt;
    bool universal = false;
    std::optional<runir::kr::classifier::ClassifierView> classifier = std::nullopt;
    /// Counts distinct admitted states in ALL, admitted state occurrences in NONE and CHOICE.
    ygg::uint_t max_num_states = std::numeric_limits<ygg::uint_t>::max();
    std::optional<std::chrono::steady_clock::duration> max_time = std::nullopt;
    StateMemorization state_memorization = StateMemorization::ALL;
    FeatureEvaluation evaluation = FeatureEvaluation::DELTA;
    /// Try alternative ordinary continuations after failure; ignored by universal search.
    bool and_backtracking = false;
    /// Skip find_solution's structural termination precondition; instead throw std::runtime_error when the search reaches
    /// a state on its current path. For programs the analysis cannot prove terminating. NONE and CHOICE then intern the
    /// states of the current path in the task repositories.
    bool throw_on_cycle = false;
};

struct ProgramSearchStatistics
{
    /// Program-state expansions started, including those yielding no successors.
    /// ALL expands each state at most once; NONE and CHOICE may repeat non-memoized states.
    /// CHOICE also counts repeated expansion until the first Choose identifies a memoized source.
    uint64_t num_expanded = 0;
    /// Program successors emitted before selection and duplicate detection; Choose emits only attempted bindings.
    /// Counts applied rules and caller returns, not rejected planning candidates or failure markers.
    /// The initial state is excluded; both counters retain work from abandoned branches and resource-limited searches.
    uint64_t num_generated = 0;
    /// Choose bindings whose subtree failed, after which the search tried the next binding or failed the Choose.
    /// Includes failures answered by memoization and work from abandoned branches and resource-limited searches.
    uint64_t num_backtracks = 0;

    /// Non-singleton Choose count on the first discovered goal's predecessor path.
    /// Counts bindings after effect filtering and is zero unless the search succeeds.
    ygg::uint_t choice_depth = 0;
    /// Maximum Choose binding count after effect filtering on that same predecessor path.
    /// Singleton choices have width one; zero if there are no choices or the search does not succeed.
    std::size_t choice_width = 0;
};

template<tyr::TaskKind Kind>
struct ProgramProofResults
{
    policy::ProofStatus status = policy::ProofStatus::SUCCESS;
    runir::kr::TaskContextPtr<Kind> task_context_owner;
    /// ALL retains every explored transition. NONE and CHOICE materialize only the selected
    /// solution or diagnostic path after search, with owned states independent of search memorization.
    /// CHOICE may also retain interned choice sources in the task repository outside this graph.
    std::shared_ptr<policy::ProgramProofGraph<Kind>> graph;
    std::optional<tyr::planning::OwnedPlanBuilderView<tyr::DeterministicTag, Kind>> plan = std::nullopt;
    runir::VertexIndexList deadend_states;
    runir::VertexIndexList open_states;
    ProgramSearchStatistics statistics;

    [[nodiscard]] bool is_successful() const noexcept { return status == policy::ProofStatus::SUCCESS; }
};

}  // namespace runir::kr::policy

/// A proof search's outcome: ProgramProofResults(status=..., its graph's size, its state sets' sizes and statistics).
template<tyr::TaskKind Kind>
struct fmt::formatter<runir::kr::policy::ProgramProofResults<Kind>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::ProgramProofResults<Kind>& value, fmt::format_context& context) const;
};

#endif
