// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"
#include "planning_fixtures.hpp"

#include <algorithm>
#include <chrono>
#include <concepts>
#include <cstdint>
#include <filesystem>
#include <gtest/gtest.h>
#include <ranges>
#include <runir/datasets/state_graph.hpp>
#include <runir/kr/database/syntax/query_repository.hpp>
#include <runir/kr/dl/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/ps/base/detail/successor_expander_impl.hpp>
#include <runir/kr/ps/base/dl/parser.hpp>
#include <runir/kr/ps/base/dl/sketch_factory.hpp>
#include <runir/kr/ps/base/repository.hpp>
#include <runir/kr/ps/base/sketch_executor.hpp>
#include <tyr/planning/axioms/axiom_evaluator.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/successors/successor_generator.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>
#include <yggdrasil/execution/onetbb.hpp>

namespace runir::tests
{

TEST(RunirTests, ProofStatusToString)
{
    using kr::ps::ProofStatus;
    EXPECT_EQ(kr::ps::to_string(ProofStatus::SUCCESS), "success");
    EXPECT_EQ(kr::ps::to_string(ProofStatus::FAILURE), "failure");
    EXPECT_EQ(kr::ps::to_string(ProofStatus::OUT_OF_TIME), "out_of_time");
    EXPECT_EQ(kr::ps::to_string(ProofStatus::OUT_OF_STATES), "out_of_states");
    EXPECT_THROW((void) kr::ps::to_string(static_cast<ProofStatus>(255)), std::invalid_argument);
}

namespace
{

}  // namespace

}  // namespace runir::tests
