// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DETAIL_SEARCH_SPACE_HPP_
#define RUNIR_KR_POLICY_DETAIL_SEARCH_SPACE_HPP_

#include "runir/kr/task_context.hpp"

#include <algorithm>
#include <tyr/planning/environments/deterministic/environment.hpp>
#include <tyr/planning/environments/deterministic/plans/plan_view.hpp>
#include <tyr/planning/environments/deterministic/plans/plans.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::policy::detail
{

/// The plan to `goal`, replayed from the initial node: the actions of the nodes on goal's parent path, the root's
/// excluded. `parent(node)` is the node's parent, or nullptr at the root.
template<tyr::TaskKind Kind, typename Node, typename Parent>
tyr::planning::OwnedPlanBuilderView<tyr::DeterministicTag, Kind>
extract_total_ordered_plan(const Node& goal,
                           Parent parent,
                           const std::type_identity_t<tyr::planning::NodeBuilderView<Kind>>& initial_node,
                           runir::kr::TaskContext<Kind>& context)
{
    auto actions = urd::Store<urd::sequence<tyr::formalism::ActionRowView>> {};
    for (const Node* node = &goal; const Node* next = parent(*node); node = next)
        if (node->action)
            actions.push_back(*node->action);
    std::ranges::reverse(actions);
    auto& search = *context.search_context;
    auto environment = tyr::planning::Environment<tyr::DeterministicTag, Kind>(search.successor_generator, search.state_repository, search.axiom_evaluator);
    return tyr::planning::OwnedPlanBuilderView<tyr::DeterministicTag, Kind>(tyr::planning::replay_plan<Kind>(environment, initial_node, actions),
                                                                            search.state_repository.get());
}

}  // namespace runir::kr::policy::detail

#endif
