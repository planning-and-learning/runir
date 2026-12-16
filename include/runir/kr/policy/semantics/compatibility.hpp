// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_COMPATIBILITY_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_COMPATIBILITY_HPP_

#include "runir/kr/description_logic/syntax/datas.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/evaluation.hpp"
#include "runir/kr/features/semantics/state_evaluation_context.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"
#include "runir/kr/policy/syntax/condition_view.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/features/semantics/evaluation.hpp"
#include "runir/kr/policy/semantics/transition_evaluation_context.hpp"
#include "runir/kr/policy/syntax/effect_view.hpp"
#include "runir/kr/policy/semantics/evaluation_environment.hpp"
#include "runir/kr/policy/syntax/rule_variant_view.hpp"
#include "runir/kr/policy/syntax/rule_view.hpp"

#include <concepts>
#include <cstddef>
#include <ranges>
#include <tyr/planning/declarations.hpp>
#include <urd/elements/flat_containers.hpp>
#include <variant>

namespace runir::kr::policy
{

template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, runir::kr::policy::ConditionObservationTag<FeatureTag> ObservationTag, typename C, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
bool is_compatible_with(urd::index_view<runir::kr::policy::ConcreteCondition<FeatureTag, ObservationTag>, C> condition, Context& context)
{
    const auto value = runir::kr::features::value(runir::kr::features::evaluate<Kind>(condition.feature(), context));
    if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::BooleanTag> && std::same_as<ObservationTag, runir::kr::policy::Positive>)
        return value;
    else if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::BooleanTag> && std::same_as<ObservationTag, runir::kr::policy::Negative>)
        return !value;
    else if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::NumericalTag> && std::same_as<ObservationTag, runir::kr::policy::EqualZero>)
        return value == 0;
    else if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::NumericalTag> && std::same_as<ObservationTag, runir::kr::policy::GreaterZero>)
        return value > 0;
}

/// Whether an effect holds between a feature's value before (read through `source`, called only when the effect
/// compares with it) and its value `target` after.
template<runir::kr::features::FeatureTag FeatureTag, runir::kr::policy::EffectObservationTag<FeatureTag> ObservationTag, typename Value, std::invocable Source>
bool effect_holds(const Value& target, const Source& source)
{
    if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::BooleanTag> && std::same_as<ObservationTag, runir::kr::policy::Positive>)
        return target;
    else if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::BooleanTag> && std::same_as<ObservationTag, runir::kr::policy::Negative>)
        return !target;
    else if constexpr (std::same_as<ObservationTag, runir::kr::policy::Unchanged>)
        return source() == target;
    else if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::NumericalTag> && std::same_as<ObservationTag, runir::kr::policy::Increases>)
        return target > source();
    else if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::NumericalTag> && std::same_as<ObservationTag, runir::kr::policy::Decreases>)
        return target < source();
}

template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, runir::kr::policy::EffectObservationTag<FeatureTag> ObservationTag, typename C, runir::kr::policy::TransitionEvaluationContextConcept<Kind> Context>
bool is_compatible_with(urd::index_view<runir::kr::policy::ConcreteEffect<FeatureTag, ObservationTag>, C> effect, Context& context)
{
    const auto target = runir::kr::features::value(runir::kr::features::evaluate<Kind>(effect.feature(), context.target_context()));
    return effect_holds<FeatureTag, ObservationTag>(target,
                                                    [&] { return runir::kr::features::value(runir::kr::features::evaluate<Kind>(effect.feature(), context.source_context())); });
}

/// Whether a call rule's effects hold from the call to the return: `values` are its effect features' values at the call
/// (its Boolean and its numerical effects, each in effect order), `context` the caller's at the return.
template<tyr::TaskKind Kind, typename C, typename Values, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
bool call_effects_hold(urd::index_view<runir::kr::policy::Rule<runir::kr::policy::CallTag>, C> rule, const Values& values, Context& context)
{
    auto boolean_position = std::size_t { 0 };
    auto numerical_position = std::size_t { 0 };
    for (const auto effect : rule.effects())
    {
        const auto holds = std::visit(
            [&]<runir::kr::features::FeatureTag FeatureTag, typename ObservationTag, typename EC>(
                urd::index_view<runir::kr::policy::ConcreteEffect<FeatureTag, ObservationTag>, EC> concrete)
            {
                const auto target = runir::kr::features::value(runir::kr::features::evaluate<Kind>(concrete.feature(), context));
                const auto position = std::same_as<FeatureTag, runir::kr::description_logic::BooleanTag> ? boolean_position++ : numerical_position++;
                return effect_holds<FeatureTag, ObservationTag>(
                    target,
                    [&] { return values.template arguments<FeatureTag>()[static_cast<std::ptrdiff_t>(position)].value(); });
            },
            effect);
        if (!holds)
            return false;
    }
    return true;
}

/// Whether all conditions hold in a state: a condition reads the source state only.
template<tyr::TaskKind Kind, std::ranges::input_range Range, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
bool all_conditions_hold(const Range& conditions, Context& context)
{
    for (const auto condition : conditions)
        if (!std::visit([&](auto concrete) { return runir::kr::policy::is_compatible_with<Kind>(concrete, context); }, condition))
            return false;
    return true;
}

/// Whether all effects hold on a transition: an effect compares the target with the source.
template<tyr::TaskKind Kind, std::ranges::input_range Range, runir::kr::policy::TransitionEvaluationContextConcept<Kind> Context>
bool all_effects_hold(const Range& effects, Context& context)
{
    for (const auto effect : effects)
        if (!std::visit([&](auto concrete) { return runir::kr::policy::is_compatible_with<Kind>(concrete, context); }, effect))
            return false;
    return true;
}

}  // namespace runir::kr::policy

namespace runir::kr::policy
{

using runir::kr::policy::is_compatible_with;

template<tyr::TaskKind Kind, RuleKind Tag, typename C, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
bool conditions_are_compatible(urd::index_view<Rule<Tag>, C> rule, Context& context)
{ return all_conditions_hold<Kind>(rule.conditions(), context); }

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
         runir::kr::features::EvaluationModeTag Mode>
bool rule_is_applicable(urd::index_view<Rule<RuleKindT>, C> rule,
                        S state,
                        const PS& planning_state,
                        runir::kr::TaskContext<Kind>& task_context,
                        EvaluationEnvironment<Kind, Mode>& environment)
{
    if (!has_current_source<Kind>(rule, state))
        return false;
    environment.select_source(state);
    return urd::visit_view(state.module_state(),
                           [&](const auto& module_)
                           {
                               auto state_context = environment.make_state_context(task_context, planning_state, module_.arguments(), module_.registers());
                               return conditions_are_compatible<Kind>(rule, state_context);
                           });
}

template<tyr::TaskKind Kind, RuleKind Tag, typename C, runir::kr::policy::TransitionEvaluationContextConcept<Kind> Context>
bool is_compatible_with(urd::index_view<Rule<Tag>, C> rule, Context& context)
{
    if (!conditions_are_compatible<Kind>(rule, context.source_context()))
        return false;

    if constexpr (requires { rule.effects(); })
        return all_effects_hold<Kind>(rule.effects(), context);

    return true;
}

template<tyr::TaskKind Kind, typename C, runir::kr::policy::TransitionEvaluationContextConcept<Kind> Context>
bool is_compatible_with(urd::index_view<policy::RuleVariant, C> rule, Context& context)
{
    return std::visit([&](auto child) { return runir::kr::policy::is_compatible_with<Kind>(child, context); }, rule.get_variant());
}

}  // namespace runir::kr::policy

#endif
