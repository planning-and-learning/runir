// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_PROGRAM_STEP_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_PROGRAM_STEP_HPP_

#include "runir/datasets/state_graph.hpp"
#include "runir/kr/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/semantics/execution_declarations.hpp"
#include "runir/kr/policy/semantics/labeled_node.hpp"

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <tyr/planning/environments/deterministic/successors/successor_view.hpp>
#include <tyr/planning/nodes/node_view.hpp>
#include <utility>

namespace runir::kr::policy
{

/// Local rule and caller-return outcomes; whole-search completion and limits use ProofStatus.
enum class ProgramOutcome : std::uint8_t
{
    APPLIED,
    RESTORED_CALLER,
    FAILURE,
    NO_APPLICABLE_ACTION,
    MALFORMED_CALL,
};

constexpr std::string_view to_string(ProgramOutcome outcome)
{
    switch (outcome)
    {
        case ProgramOutcome::APPLIED:
            return "applied";
        case ProgramOutcome::RESTORED_CALLER:
            return "restored_caller";
        case ProgramOutcome::FAILURE:
            return "failure";
        case ProgramOutcome::NO_APPLICABLE_ACTION:
            return "no_applicable_action";
        case ProgramOutcome::MALFORMED_CALL:
            return "malformed_call";
    }
    throw std::invalid_argument("invalid ProgramOutcome");
}

/// One rule application or caller return, including local failures whose target remains the source state.
/// Search completion and resource limits are reported separately from these steps.
/// Its target is the program state as the execution storage holds it (urd's insert interns it), its planning successor
/// the action and the node reached, its state built.
template<tyr::TaskKind Kind>
struct ProgramStep
{
    /// Keeps the task's repositories alive while the step refers to them.
    runir::kr::TaskContextPtr<Kind> task_context;
    ProgramOutcome status;
    StoredProgramState<Kind> target;
    std::optional<urd::data<datasets::StateGraphEdgeLabel>> state_transition = std::nullopt;
    std::optional<RuleVariantView> rule = std::nullopt;
    /// The planning successor (LabeledNode::pack).
    std::optional<tyr::planning::OwnedSuccessorBuilderView<tyr::DeterministicTag, Kind>> planning_successor = std::nullopt;

    ProgramStep(ProgramOutcome status_, StoredProgramState<Kind> target_, runir::kr::TaskContextPtr<Kind> task_context_) :
        task_context(std::move(task_context_)),
        status(status_),
        target(std::move(target_))
    {
    }

    [[nodiscard]] std::string_view status_name() const { return to_string(status); }
};

}  // namespace runir::kr::policy

#endif
