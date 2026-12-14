// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_COMPATIBILITY_HPP_
#define RUNIR_KR_POLICY_COMPATIBILITY_HPP_

#include "runir/kr/policy/evaluation_environment.hpp"
#include "runir/kr/policy/rule_view.hpp"
#include "runir/kr/policy/rule_variant_view.hpp"

#include <concepts>
#include <urd/elements/flat_containers.hpp>
#include "runir/kr/dl/semantics/evaluation_context.hpp"
#include "runir/kr/policy/dl/compatibility.hpp"
#include "runir/kr/policy/declarations.hpp"
#include <ranges>
#include <variant>

namespace runir::kr::policy
{

/// A context that conditions and effects can be checked against: a state or a transition evaluation context.
template<typename C, typename Kind>
concept CompatibilityContext =
    tyr::TaskKind<Kind>
    && (runir::kr::dl::semantics::EvaluationContextConcept<C, Kind> || runir::kr::policy::dl::TransitionEvaluationContextConcept<C, Kind>);

template<tyr::TaskKind Kind, std::ranges::input_range Range, CompatibilityContext<Kind> Context>
bool all_compatible(const Range& values, Context& context)
{
    for (const auto value : values)
        if (!std::visit([&](auto concrete) { return runir::kr::policy::is_compatible_with<Kind>(concrete, context); }, value))
            return false;
    return true;
}

}  // namespace runir::kr::policy

namespace runir::kr::policy
{

using runir::kr::policy::is_compatible_with;

template<tyr::TaskKind Kind, RuleKind Tag, typename C, policy::CompatibilityContext<Kind> Context>
bool conditions_are_compatible(urd::index_view<Rule<Tag>, C> rule, Context& context)
{ return all_compatible<Kind>(rule.conditions(), context); }

template<tyr::TaskKind Kind, RuleKind RuleKindT, typename C, urd::ViewOf<ProgramState<Kind>> S>
bool has_current_source(urd::index_view<Rule<RuleKindT>, C> rule, S state)
{
    return rule.source() == urd::visit_view(state.module_state(), [](const auto& activation) { return urd::interned_view(activation.memory_state()); });
}

// Reject the source memory before evaluating conditions in the reusable environment.
template<tyr::TaskKind Kind,
         RuleKind RuleKindT,
         typename C,
         urd::ViewOf<ProgramState<Kind>> S,
         tyr::planning::StateBuilderViewConcept<Kind> PS,
         runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy>
bool rule_is_applicable(urd::index_view<Rule<RuleKindT>, C> rule, S state, const PS& planning_state, EvaluationEnvironment<Kind, EvaluationPolicy>& environment)
{
    if (!has_current_source<Kind>(rule, state))
        return false;
    environment.select_source(state);
    return urd::visit_view(state.module_state(),
                           [&](const auto& module_)
                           {
                               auto state_context = environment.make_dl_context(planning_state, module_.arguments(), module_.registers());
                               return conditions_are_compatible<Kind>(rule, state_context);
                           });
}

template<tyr::TaskKind Kind, RuleKind Tag, typename C, runir::kr::policy::dl::TransitionEvaluationContextConcept<Kind> Context>
bool is_compatible_with(urd::index_view<Rule<Tag>, C> rule, Context& context)
{
    if (!conditions_are_compatible<Kind>(rule, context))
        return false;

    if constexpr (requires { rule.effects(); })
        return all_compatible<Kind>(rule.effects(), context);

    return true;
}

template<tyr::TaskKind Kind, typename C, runir::kr::policy::dl::TransitionEvaluationContextConcept<Kind> Context>
bool is_compatible_with(urd::index_view<policy::RuleVariant, C> rule, Context& context)
{
    return std::visit([&](auto child) { return runir::kr::policy::is_compatible_with<Kind>(child, context); }, rule.get_variant());
}

}  // namespace runir::kr::policy

#endif
