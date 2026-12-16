// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/description_logic/adaptors/semantics/evaluation.hpp"
#include "runir/kr/datalog/adaptors/semantics/evaluation.hpp"
#include "runir/kr/measures/adaptors/semantics/evaluation.hpp"
#include "runir/kr/arithmetic/adaptors/semantics/evaluation.hpp"
#include "runir/kr/propositional/adaptors/semantics/evaluation.hpp"
#include "runir/kr/relational/adaptors/semantics/evaluation.hpp"
#include "runir/kr/indexicals/adaptors/semantics/evaluation.hpp"
#include "runir/kr/datalog/adaptors/syntax/program_view.hpp"
#include "runir/kr/description_logic/adaptors/syntax/inputs.hpp"
#include "runir/kr/indexicals/adaptors/syntax/feature_view.hpp"
#include "runir/kr/measures/adaptors/syntax/feature_view.hpp"
#include "runir/kr/arithmetic/adaptors/syntax/feature_view.hpp"
#include "runir/kr/propositional/adaptors/syntax/feature_view.hpp"
#include "runir/kr/relational/adaptors/syntax/feature_view.hpp"
#include "runir/kr/features/semantics/bound_values.hpp"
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

/// Binds the inputs of a feature's concrete feature in its language's context, once per state: the features bound to
/// them are evaluated first (their values and changes, in the contexts of `context`) and handed to the language, which
/// reads nothing else of the other languages.
template<tyr::TaskKind Kind, typename Concrete, typename LanguageContext, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
void bind(Concrete concrete, LanguageContext& language_context, Context& context)
{
    if (inputs_bound<Kind>(concrete, language_context))
        return;
    auto values = BoundValues {};
    for_each_bound_feature(concrete,
                           [&](auto bound) { values.assign(bound, runir::kr::features::evaluate<Kind>(bound, context), runir::kr::features::change<Kind>(bound, context)); });
    bind_inputs<Kind>(concrete, values, language_context);
}

/// A feature's value in a state: its concrete feature's, evaluated in its language's context once its inputs are bound
/// (bind), in the form that language returns it (Value: read with urd::visit_view).
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename C, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
Value<FeatureTag> evaluate(urd::index_view<Feature<FeatureTag>, C> feature, Context& context)
{
    return std::visit(
        [&](auto concrete) -> Value<FeatureTag>
        {
            constexpr auto position = language_position<typename decltype(concrete)::value_type>;
            auto& language_context = context.template language_context<position>(context.stratum(feature));
            bind<Kind>(concrete, language_context, context);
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
            bind<Kind>(concrete, language_context, context);
            return change<Kind>(concrete, language_context);
        },
        feature.variant());
}

}  // namespace runir::kr::features

#endif
