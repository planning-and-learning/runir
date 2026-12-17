// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/semantics/incremental/delta.hpp"

#include <urd/config.hpp>

namespace runir::kr::relational::incremental::detail
{
void require_initialized(bool initialized)
{
    if (!initialized)
        throw std::logic_error("Incremental evaluation: initialize before use.");
}
}

namespace runir::kr::relational::incremental::detail
{
void apply_delta(const features::incremental::Delta<features::RelationTag>& delta, ygg::FreeScratchRelation& result)
{
    const auto [added, removed] = delta.change();
    for (const auto& held : removed.rows())
        ygg::with_values(held,
                         [&](const auto& values)
                         {
                             [[maybe_unused]] const bool erased = result.erase(values);
                             URD_ASSUME(erased);  // a removed row is in the result
                         });
    for (const auto& held : added.rows())
        ygg::with_values(held, [&](const auto& values) { result.insert(values); });
}
}
