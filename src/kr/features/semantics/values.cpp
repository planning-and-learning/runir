// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/features/semantics/values.hpp"

#include "runir/kr/features/semantics/value_repository.hpp"


namespace runir::kr::features
{

// A relation value is read through ygg's relation views.
static_assert(ygg::RelationViewConcept<ygg::FreeRelationView, ygg::Schema>);

}  // namespace runir::kr::features
