// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_DETAIL_RULE_EVALUATION_RULE_HPP_
#define RUNIR_KR_PS_BASE_DETAIL_RULE_EVALUATION_RULE_HPP_

#include "runir/kr/ps/base/compatibility.hpp"
#include "runir/kr/ps/base/detail/rule_evaluation/context.hpp"

namespace runir::kr::ps::base::detail
{

/// One bound rule; all mutable evaluation storage belongs to RuleEvaluators.
class RuleEvaluator
{
    RuleView m_rule;

public:
    explicit RuleEvaluator(RuleView rule) : m_rule(rule) {}

    [[nodiscard]] auto get_rule() const noexcept { return m_rule; }

    template<tyr::TaskKind Kind, runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy>
    bool matches(RuleEvaluationContext<BaseFamilyTag, Kind, void, tyr::planning::SharedStateBuilderView<Kind>, EvaluationPolicy>& context,
                 tyr::planning::SharedStateBuilderView<Kind> source,
                 tyr::planning::SharedStateBuilderView<Kind> target) const
    {
        auto transition = context.make_dl_transition_context(source, target);
        return runir::kr::ps::base::is_compatible_with<Kind>(m_rule, transition);
    }
};

}  // namespace runir::kr::ps::base::detail

#endif
