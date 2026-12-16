// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/features/languages_semantics.hpp"
#include "runir/kr/features/semantics/input_values.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/state_evaluation_context.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <urd/elements/flat_containers.hpp>
#include <optional>
#include <variant>

namespace runir::kr::features
{

template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename C, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
Value<FeatureTag> evaluate(urd::index_view<Feature<FeatureTag>, C> feature, Context& context);

template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename C, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
std::optional<Change<FeatureTag>> change(urd::index_view<Feature<FeatureTag>, C> feature, Context& context);

/// Binds the inputs a feature's concrete feature reads (its language's for_each_input) in its language's context, each
/// once per state: the feature bound to it is evaluated first (its value and change, in the contexts of `context`) and
/// handed to the input's language (bind_input), which reads nothing else of the other languages.
template<tyr::TaskKind Kind, typename Concrete, typename LanguageContext, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
void bind_inputs(Concrete concrete, LanguageContext& language_context, Context& context)
{
    for_each_input(concrete,
                   [&](auto input)
                   {
                       if (bound(input, language_context))
                           return;
                       const auto feature = input.feature();
                       bind_input(input, runir::kr::features::evaluate<Kind>(feature, context), runir::kr::features::change<Kind>(feature, context), language_context);
                   });
}

/// A feature's value in a state: its concrete feature's, evaluated in its language's context once its inputs are bound
/// (bind_inputs), in the form that language returns it (Value: read with urd::visit_view).
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename C, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
Value<FeatureTag> evaluate(urd::index_view<Feature<FeatureTag>, C> feature, Context& context)
{
    return std::visit(
        [&](auto concrete) -> Value<FeatureTag>
        {
            constexpr auto position = language_position<typename decltype(concrete)::value_type>;
            auto& language_context = context.template language_context<position>(context.stratum(feature));
            bind_inputs<Kind>(concrete, language_context, context);
            return evaluate<Kind>(concrete, language_context);
        },
        feature.variant());
}

/// A feature's change into the context's state, as its language reports it (Change); none where its language knows no
/// exact change (a full context, the first state of an invocation, a node initialized again).
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename C, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
std::optional<Change<FeatureTag>> change(urd::index_view<Feature<FeatureTag>, C> feature, Context& context)
{
    return std::visit(
        [&](auto concrete) -> std::optional<Change<FeatureTag>>
        {
            constexpr auto position = language_position<typename decltype(concrete)::value_type>;
            auto& language_context = context.template language_context<position>(context.stratum(feature));
            bind_inputs<Kind>(concrete, language_context, context);
            return change<Kind>(concrete, language_context);
        },
        feature.variant());
}

}  // namespace runir::kr::features

#endif
