// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DETAIL_RULE_EVALUATION_POLICY_HPP_
#define RUNIR_KR_POLICY_DETAIL_RULE_EVALUATION_POLICY_HPP_

#include "runir/kr/policy/compatibility.hpp"
#include "runir/kr/policy/detail/execution_step.hpp"
#include "runir/kr/policy/detail/rule_evaluation/context.hpp"
#include "runir/kr/policy/labeled_node.hpp"
#include "runir/kr/policy/rule_evaluator_concepts.hpp"

#include <concepts>
#include <tyr/planning/environments/deterministic/successors/successor_view.hpp>
#include <tyr/planning/nodes/node_view.hpp>
#include <utility>

namespace runir::kr::policy::detail
{

/// A Policy rule: matched on the planning successors of the shared batch (one transition each).
template<tyr::TaskKind Kind>
class PolicyRuleEvaluator
{
    RuleView<PolicyTag> m_rule;
    RuleVariantView m_variant;

public:
    using RuleTag = PolicyTag;

    PolicyRuleEvaluator(RuleView<PolicyTag> rule, RuleVariantView variant) : m_rule(rule), m_variant(variant) {}

    [[nodiscard]] auto rule() const noexcept { return m_rule; }

    [[nodiscard]] auto get_variant() const noexcept { return m_variant; }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
             ExecutionStorageConcept<Kind> Storage,
             urd::ViewOf<ProgramState<Kind>> State,
             tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
             typename Candidate,
             ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
    bool matches(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                 State state,
                 const policy::LabeledNode<Kind, Candidate, Binding>& candidate) const
    {
        if (!policy::has_current_source<Kind>(m_rule, state))
            return false;
        auto transition = context.make_dl_transition_context(state, candidate);
        return is_compatible_with<Kind>(m_rule, transition);
    }
};

}  // namespace runir::kr::policy::detail

#endif
