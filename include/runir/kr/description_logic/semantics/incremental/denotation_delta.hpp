// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_DENOTATION_DELTA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_DENOTATION_DELTA_HPP_

#include "runir/kr/description_logic/semantics/denotation_view.hpp"

namespace runir::kr::description_logic::semantics::incremental
{

/// Net membership changes. Views borrow the task repository; buffers are retained.
template<ConceptOrRoleTag Category>
struct DenotationDelta
{
    DenotationElementViewList<Category> added;
    DenotationElementViewList<Category> removed;

    void clear() noexcept
    {
        added.clear();
        removed.clear();
    }

    [[nodiscard]] bool empty() const noexcept { return added.empty() && removed.empty(); }

    /// The (added, removed) change, as a query's delta gives it.
    [[nodiscard]] std::pair<const DenotationElementViewList<Category>&, const DenotationElementViewList<Category>&> change() const noexcept
    { return { added, removed }; }
};

}  // namespace runir::kr::description_logic::semantics::incremental

#endif
