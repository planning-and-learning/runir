// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/semantics/incremental/join.hpp"

namespace runir::kr::relational::incremental
{
JoinEvaluator::JoinEvaluator(ygg::FreeScratchRelations& scratch, const urd::data<JoinPlan>& plan) :
    m_plan(&plan),
    m_left_operand(scratch.draw(m_plan->left_columns)),
    m_right_operand(scratch.draw(m_plan->right_columns)),
    m_result(scratch.draw(m_plan->output_columns)),
    m_delta(scratch, m_plan->output_columns)
{
}
}

namespace runir::kr::relational::incremental
{
ygg::FreeRelationBuilderView JoinEvaluator::result() const&
{
    detail::require_initialized(m_initialized);
    return m_result->view();
}
}

namespace runir::kr::relational::incremental
{
const features::incremental::Delta<features::RelationTag>& JoinEvaluator::delta() const&
{
    detail::require_initialized(m_initialized);
    return m_delta;
}
}

namespace runir::kr::relational::incremental
{
size_t JoinEvaluator::memory_usage() const
{
    return urd::memory_usage(m_left_operand->relation) + urd::memory_usage(m_right_operand->relation) + urd::memory_usage(m_result->relation)
           + m_delta.memory_usage() + urd::memory_usage(m_left_index) + urd::memory_usage(m_right_index);
}
}
