// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/semantics/successor_expander_impl.hpp"
#include "successor_expander_fixtures.hpp"

#include <gtest/gtest.h>

namespace runir::tests
{

TEST(RunirTests, PolicyUnknownActionRejectedDuringPreparationLifted)
{
    expect_unknown_action_rejected_during_preparation<tyr::LiftedTag, kr::policy::ActionTag>();
    expect_unknown_action_rejected_during_preparation<tyr::LiftedTag, kr::policy::DoTag>();
}

}  // namespace runir::tests
