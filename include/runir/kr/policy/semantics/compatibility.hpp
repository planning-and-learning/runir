// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_COMPATIBILITY_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_COMPATIBILITY_HPP_

#include "runir/kr/dl/syntax/datas.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/semantics/evaluation.hpp"
#include "runir/kr/dl/semantics/evaluation_context.hpp"
#include "runir/kr/dl/semantics/state_evaluation_context.hpp"
#include "runir/kr/policy/syntax/condition_view.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/features/dl/semantics/evaluation.hpp"
#include "runir/kr/policy/semantics/transition_evaluation_context.hpp"
#include "runir/kr/policy/syntax/effect_view.hpp"
#include "runir/kr/policy/semantics/evaluation_environment.hpp"
#include "runir/kr/policy/syntax/rule_variant_view.hpp"
#include "runir/kr/policy/syntax/rule_view.hpp"

#include <concepts>
#include <ranges>
#include <tyr/planning/declarations.hpp>
#include <urd/elements/flat_containers.hpp>
#include <variant>

namespace runir::kr::policy
{

template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, runir::kr::policy::ConditionObservationTag<FeatureTag> ObservationTag, typename C, runir::kr::dl::semantics::EvaluationContextConcept<Kind> Context>
bool is_compatible_with(urd::index_view<runir::kr::policy::ConcreteCondition<FeatureTag, ObservationTag>, C> condition, Context& context)
{
    const auto value = runir::kr::features::evaluate<Kind>(condition.feature(), context).value();
    if constexpr (std::same_as<FeatureTag, runir::kr::dl::BooleanTag> && std::same_as<ObservationTag, runir::kr::policy::Positive>)
        return value;
    else if constexpr (std::same_as<FeatureTag, runir::kr::dl::BooleanTag> && std::same_as<ObservationTag, runir::kr::policy::Negative>)
        return !value;
    else if constexpr (std::same_as<FeatureTag, runir::kr::dl::NumericalTag> && std::same_as<ObservationTag, runir::kr::policy::EqualZero>)
        return value == 0;
    else if constexpr (std::same_as<FeatureTag, runir::kr::dl::NumericalTag> && std::same_as<ObservationTag, runir::kr::policy::GreaterZero>)
        return value > 0;
}

template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, runir::kr::policy::ConditionObservationTag<FeatureTag> ObservationTag, typename C, runir::kr::policy::TransitionEvaluationContextConcept<Kind> Context>
bool is_compatible_with(urd::index_view<runir::kr::policy::ConcreteCondition<FeatureTag, ObservationTag>, C> condition, Context& context)
{ return is_compatible_with<Kind>(condition, context.source_context()); }

template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, runir::kr::policy::EffectObservationTag<FeatureTag> ObservationTag, typename C, runir::kr::policy::TransitionEvaluationContextConcept<Kind> Context>
bool is_compatible_with(urd::index_view<runir::kr::policy::ConcreteEffect<FeatureTag, ObservationTag>, C> effect, Context& context)
{
    const auto target = runir::kr::features::evaluate<Kind>(effect.feature(), context.target_context()).value();

    if constexpr (std::same_as<FeatureTag, runir::kr::dl::BooleanTag> && std::same_as<ObservationTag, runir::kr::policy::Positive>)
        return target;
    else if constexpr (std::same_as<FeatureTag, runir::kr::dl::BooleanTag> && std::same_as<ObservationTag, runir::kr::policy::Negative>)
        return !target;
    else
    {
        const auto source = runir::kr::features::evaluate<Kind>(effect.feature(), context.source_context()).value();

        if constexpr (std::same_as<ObservationTag, runir::kr::policy::Unchanged>)
            return source == target;
        else if constexpr (std::same_as<FeatureTag, runir::kr::dl::NumericalTag> && std::same_as<ObservationTag, runir::kr::policy::Increases>)
            return target > source;
        else if constexpr (std::same_as<FeatureTag, runir::kr::dl::NumericalTag> && std::same_as<ObservationTag, runir::kr::policy::Decreases>)
            return target < source;
    }
}


/// A context that conditions and effects can be checked against: a state or a transition evaluation context.
template<typename C, typename Kind>
concept CompatibilityContext =
    tyr::TaskKind<Kind>
    && (runir::kr::dl::semantics::EvaluationContextConcept<C, Kind> || runir::kr::policy::TransitionEvaluationContextConcept<C, Kind>);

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

template<tyr::TaskKind Kind, RuleKind Tag, typename C, runir::kr::policy::TransitionEvaluationContextConcept<Kind> Context>
bool is_compatible_with(urd::index_view<Rule<Tag>, C> rule, Context& context)
{
    if (!conditions_are_compatible<Kind>(rule, context))
        return false;

    if constexpr (requires { rule.effects(); })
        return all_compatible<Kind>(rule.effects(), context);

    return true;
}

template<tyr::TaskKind Kind, typename C, runir::kr::policy::TransitionEvaluationContextConcept<Kind> Context>
bool is_compatible_with(urd::index_view<policy::RuleVariant, C> rule, Context& context)
{
    return std::visit([&](auto child) { return runir::kr::policy::is_compatible_with<Kind>(child, context); }, rule.get_variant());
}

}  // namespace runir::kr::policy

#endif
