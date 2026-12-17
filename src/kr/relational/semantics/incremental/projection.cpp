// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/semantics/incremental/projection.hpp"

namespace runir::kr::relational::incremental
{
bool ProjectionEvaluator::add(std::span<const ygg::Value> row)
{
    const bool inserted = m_result->insert(row).second;
    const auto slot = m_result->slot(row);
    if (inserted)
    {
        m_supports.insert_or_assign(slot, size_t { 1 });
        return true;
    }
    auto& count = m_supports.at(slot);  // a held row has its support, zero where it is pending removal
    if (count == std::numeric_limits<size_t>::max())
        throw std::overflow_error("Incremental projection: support count overflow.");
    ++count;
    return false;
}
}

namespace runir::kr::relational::incremental
{
void ProjectionEvaluator::remove(std::span<const ygg::Value> row)
{
    const auto slot = m_result->slot(row);
    const auto found = slot.is_none() ? m_supports.end() : m_supports.find(slot);
    if (found == m_supports.end() || found->second == 0)
        throw std::invalid_argument("Incremental projection: removal has no supporting row.");
    if (--m_supports.at(slot) == 0)
        m_pending_removals.push_back(slot);
}
}

namespace runir::kr::relational::incremental
{
ProjectionEvaluator::ProjectionEvaluator(ygg::FreeScratchRelations& scratch, const urd::data<ProjectionPlan>& plan) :
    m_plan(&plan),
    m_result(scratch.draw(m_plan->output_columns)),
    m_delta(scratch, m_plan->output_columns)
{
}
}

namespace runir::kr::relational::incremental
{
ygg::FreeRelationBuilderView ProjectionEvaluator::result() const&
{
    detail::require_initialized(m_initialized);
    return m_result->view();
}
}

namespace runir::kr::relational::incremental
{
const features::incremental::Delta<features::RelationTag>& ProjectionEvaluator::delta() const&
{
    detail::require_initialized(m_initialized);
    return m_delta;
}
}

namespace runir::kr::relational::incremental
{
size_t ProjectionEvaluator::memory_usage() const
{ return urd::memory_usage(m_result->relation) + m_delta.memory_usage() + urd::memory_usage(m_supports) + urd::memory_usage(m_pending_removals); }
}
