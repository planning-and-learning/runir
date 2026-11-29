// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_CONFIG_HPP_
#define RUNIR_DATASETS_CONFIG_HPP_

#include <cstdint>

namespace runir::datasets
{

enum class StateGraphCostMode : std::uint8_t
{
    UNIT_COST,
    ACTION_COST
};

enum class EquivalencePolicyMode : std::uint8_t
{
    IDENTITY,
    GI
};

}  // namespace runir::datasets

#endif
