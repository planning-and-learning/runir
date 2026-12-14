// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DL_COMPATIBILITY_HPP_
#define RUNIR_KR_POLICY_DL_COMPATIBILITY_HPP_

#include "runir/kr/dl/datas.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/semantics/evaluation.hpp"
#include "runir/kr/dl/semantics/evaluation_context.hpp"
#include "runir/kr/dl/semantics/state_evaluation_context.hpp"
#include "runir/kr/policy/dl/condition_view.hpp"
#include "runir/kr/policy/dl/effect_view.hpp"
#include "runir/kr/policy/dl/evaluation.hpp"
#include "runir/kr/policy/dl/transition_evaluation_context.hpp"
#include "runir/kr/policy/declarations.hpp"

#include <concepts>
#include <tyr/planning/declarations.hpp>
#include <urd/elements/flat_containers.hpp>

namespace runir::kr::policy
{

template<tyr::TaskKind Kind, runir::kr::policy::dl::FeatureTag FeatureTag, runir::kr::policy::dl::ConditionObservationTag<FeatureTag> ObservationTag, typename C, runir::kr::dl::semantics::EvaluationContextConcept<Kind> Context>
bool is_compatible_with(urd::index_view<runir::kr::policy::ConcreteCondition<FeatureTag, ObservationTag>, C> condition, Context& context)
{
    const auto value = runir::kr::policy::evaluate<Kind>(condition.feature(), context).value();
    if constexpr (std::same_as<FeatureTag, runir::kr::dl::BooleanTag> && std::same_as<ObservationTag, runir::kr::policy::dl::Positive>)
        return value;
    else if constexpr (std::same_as<FeatureTag, runir::kr::dl::BooleanTag> && std::same_as<ObservationTag, runir::kr::policy::dl::Negative>)
        return !value;
    else if constexpr (std::same_as<FeatureTag, runir::kr::dl::NumericalTag> && std::same_as<ObservationTag, runir::kr::policy::dl::EqualZero>)
        return value == 0;
    else if constexpr (std::same_as<FeatureTag, runir::kr::dl::NumericalTag> && std::same_as<ObservationTag, runir::kr::policy::dl::GreaterZero>)
        return value > 0;
}

template<tyr::TaskKind Kind, runir::kr::policy::dl::FeatureTag FeatureTag, runir::kr::policy::dl::ConditionObservationTag<FeatureTag> ObservationTag, typename C, runir::kr::policy::dl::TransitionEvaluationContextConcept<Kind> Context>
bool is_compatible_with(urd::index_view<runir::kr::policy::ConcreteCondition<FeatureTag, ObservationTag>, C> condition, Context& context)
{ return is_compatible_with<Kind>(condition, context.source_context()); }

template<tyr::TaskKind Kind, runir::kr::policy::dl::FeatureTag FeatureTag, runir::kr::policy::dl::EffectObservationTag<FeatureTag> ObservationTag, typename C, runir::kr::policy::dl::TransitionEvaluationContextConcept<Kind> Context>
bool is_compatible_with(urd::index_view<runir::kr::policy::ConcreteEffect<FeatureTag, ObservationTag>, C> effect, Context& context)
{
    const auto target = runir::kr::policy::evaluate<Kind>(effect.feature(), context.target_context()).value();

    if constexpr (std::same_as<FeatureTag, runir::kr::dl::BooleanTag> && std::same_as<ObservationTag, runir::kr::policy::dl::Positive>)
        return target;
    else if constexpr (std::same_as<FeatureTag, runir::kr::dl::BooleanTag> && std::same_as<ObservationTag, runir::kr::policy::dl::Negative>)
        return !target;
    else
    {
        const auto source = runir::kr::policy::evaluate<Kind>(effect.feature(), context.source_context()).value();

        if constexpr (std::same_as<ObservationTag, runir::kr::policy::dl::Unchanged>)
            return source == target;
        else if constexpr (std::same_as<FeatureTag, runir::kr::dl::NumericalTag> && std::same_as<ObservationTag, runir::kr::policy::dl::Increases>)
            return target > source;
        else if constexpr (std::same_as<FeatureTag, runir::kr::dl::NumericalTag> && std::same_as<ObservationTag, runir::kr::policy::dl::Decreases>)
            return target < source;
    }
}

}  // namespace runir::kr::policy

#endif
