// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/semantics/successor_expander_impl.hpp"
#include "successor_expander_fixtures.hpp"

#include <gtest/gtest.h>
#include <ranges>
#include <urd/repr/values/unordered_flat_set.hpp>
#include <urd/store.hpp>

namespace runir::tests
{

namespace
{

static_assert(kr::policy::EmitConcept<bool (*)(kr::policy::ProgramStep<tyr::GroundTag>), kr::policy::ProgramStep<tyr::GroundTag>>);
static_assert(!kr::policy::EmitConcept<void (*)(kr::policy::ProgramStep<tyr::GroundTag>), kr::policy::ProgramStep<tyr::GroundTag>>);
static_assert(kr::policy::StopConcept<bool (*)()>);
static_assert(!kr::policy::StopConcept<void (*)()>);

// Interned sources can be inspected by the expander, but emission needs the storage's builder views.
static_assert(
    []<typename State>()
    {
        using Evaluators = kr::policy::detail::RuleEvaluators<tyr::GroundTag, kr::features::FullEvaluationTag>;
        using Step = kr::policy::ProgramStep<tyr::GroundTag>;
        return !requires(Evaluators& evaluators,
                         State state,
                         tyr::planning::SharedStateBuilderView<tyr::GroundTag> planning_state,
                         bool (*emit)(Step),
                         bool (*stop)()) { evaluators.for_each_successor(state, planning_state, emit, stop); };
    }.template operator()<kr::policy::ProgramStateView<tyr::GroundTag>>());

}  // namespace

TEST(RunirTests, PolicyUnknownActionRejectedDuringPreparationGround)
{
    expect_unknown_action_rejected_during_preparation<tyr::GroundTag, kr::policy::ActionTag>();
    expect_unknown_action_rejected_during_preparation<tyr::GroundTag, kr::policy::DoTag>();
}

}  // namespace runir::tests
