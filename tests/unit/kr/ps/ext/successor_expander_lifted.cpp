// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "successor_expander_fixtures.hpp"

#include <gtest/gtest.h>
#include <runir/kr/ps/ext/detail/successor_expander_impl.hpp>

namespace runir::tests
{

TEST(RunirTests, ExtUnknownActionRejectedDuringPreparationLifted)
{
    expect_unknown_action_rejected_during_preparation<tyr::LiftedTag, kr::ps::ext::ActionTag>();
    expect_unknown_action_rejected_during_preparation<tyr::LiftedTag, kr::ps::ext::DoTag>();
}

}  // namespace runir::tests
