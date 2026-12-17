// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_DELTA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_DELTA_HPP_

#include "runir/kr/description_logic/semantics/denotation_view.hpp"
#include "runir/kr/features/semantics/incremental/delta.hpp"

namespace runir::kr::features::incremental
{

/// A DL concept's or role's change: the elements it gained and lost. Views borrow the task repository; buffers are
/// retained.
template<runir::kr::description_logic::ConceptOrRoleTag Category>
struct Delta<Category>
{
    runir::kr::description_logic::semantics::DenotationElementViewList<Category> added;
    runir::kr::description_logic::semantics::DenotationElementViewList<Category> removed;

    void clear() noexcept
    {
        added.clear();
        removed.clear();
    }

    [[nodiscard]] bool empty() const noexcept { return added.empty() && removed.empty(); }

    /// The (added, removed) change, as a query's delta gives it.
    [[nodiscard]] std::pair<const runir::kr::description_logic::semantics::DenotationElementViewList<Category>&, const runir::kr::description_logic::semantics::DenotationElementViewList<Category>&> change() const noexcept
    { return { added, removed }; }
};

}  // namespace runir::kr::features::incremental

#endif
