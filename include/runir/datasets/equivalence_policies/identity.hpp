// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_EQUIVALENCE_POLICIES_IDENTITY_HPP_
#define RUNIR_DATASETS_EQUIVALENCE_POLICIES_IDENTITY_HPP_

#include "runir/datasets/equivalence_policy.hpp"

#include <concepts>

namespace runir::datasets
{

struct IdentityEquivalenceTag
{
};

template<>
struct EquivalencePolicy<IdentityEquivalenceTag>
{
    template<tyr::TaskKind Kind, std::invocable Allocate>
    StateGraphVertexRef get_or_create_representative(const StateGraphVertexCandidate<Kind>& /*candidate*/, Allocate allocate)
    { return allocate(); }
};

}  // namespace runir::datasets

#endif
