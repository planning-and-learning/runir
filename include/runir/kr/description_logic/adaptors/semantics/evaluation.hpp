// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/description_logic/adaptors/semantics/denotations.hpp"
#include "runir/kr/description_logic/semantics/evaluation.hpp"
#include "runir/kr/description_logic/semantics/evaluation_detail.hpp"
#include "runir/kr/description_logic/semantics/evaluation_policy.hpp"
#include "runir/kr/description_logic/semantics/evaluation_context.hpp"
#include "runir/kr/description_logic/adaptors/syntax/feature_view.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"
#include "runir/kr/description_logic/syntax/inputs.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/description_logic/semantics/incremental/evaluation_decl.hpp"
#include "runir/kr/features/semantics/bound_values.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <variant>

namespace runir::kr::description_logic::adaptors
{

/// Whether a DL context is a full one (StateEvaluationContext): its inputs can be bound as features read them.
template<typename T>
struct IsFullContext : std::false_type
{
};

template<tyr::TaskKind Kind>
struct IsFullContext<runir::kr::description_logic::semantics::StateEvaluationContext<Kind>> : std::true_type
{
};

/// Whether the inputs `feature` reads are bound in its DL context: a delta context's are bound when it is made, a full
/// one's as features read them.
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename C, typename LanguageContext>
bool inputs_bound(urd::index_view<ConcreteFeature<FeatureTag>, C> feature, LanguageContext& language_context)
{
    if constexpr (IsFullContext<LanguageContext>::value)
    {
        const auto& inputs = language_context.inputs();
        if (inputs.complete())
            return true;
        auto result = true;
        runir::kr::description_logic::for_each_input(feature.feature(),
                                                     [&]<typename Category, typename D>(urd::index_view<runir::kr::description_logic::Input<Category>, D> input)
                                                     { result = result && inputs.contains(input.slot()); });
        return result;
    }
    else
        return true;
}

/// Binds the inputs `feature` reads that its full DL context does not bind yet: each the value of its bound feature
/// (`values`), as a DL denotation.
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename C, typename LanguageContext>
void bind_inputs(urd::index_view<ConcreteFeature<FeatureTag>, C> feature, const runir::kr::features::BoundValues& values, LanguageContext& language_context)
{
    if constexpr (IsFullContext<LanguageContext>::value)
    {
        auto& inputs = language_context.inputs();
        runir::kr::description_logic::for_each_input(feature.feature(),
                                      [&]<typename Category, typename D>(urd::index_view<runir::kr::description_logic::Input<Category>, D> input)
                                      {
                                          if (inputs.contains(input.slot()))
                                              return;
                                          inputs.assign(input.slot(),
                                                        as_denotation<Category>(values.value(input.feature()),
                                                                                language_context.builder(),
                                                                                language_context.denotation_repository(),
                                                                                runir::kr::description_logic::semantics::detail::num_objects<Kind>(language_context)));
                                      });
    }
    else
        throw std::logic_error("DL evaluation: a delta context's inputs are bound when it is made.");
}

template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename C, runir::kr::description_logic::semantics::EvaluationContextConcept<Kind> Context>
runir::kr::features::Value<FeatureTag> evaluate(urd::index_view<ConcreteFeature<FeatureTag>, C> feature, Context& context)
{
    using runir::kr::description_logic::semantics::evaluate;
    return std::visit([&](auto expression) -> runir::kr::features::Value<FeatureTag> { return evaluate<Kind>(expression, context); }, feature.feature());
}

/// Whether a DL context is a delta one (an incremental StateEvaluation): its nodes may hold the exact change of the
/// transition into its state.
template<typename T>
struct IsDeltaContext : std::false_type
{
};

template<tyr::TaskKind Kind, typename Context>
struct IsDeltaContext<runir::kr::description_logic::semantics::incremental::StateEvaluation<Kind, Context>> : std::true_type
{
};

/// A DL feature's change into the current state, where its node was updated from the transition (its delta is
/// exact); none in a full context or where the node was initialized.
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename C, typename Context>
std::optional<runir::kr::features::Change<FeatureTag>> change(urd::index_view<ConcreteFeature<FeatureTag>, C> feature, Context& context)
{
    if constexpr (IsDeltaContext<Context>::value)
        return std::visit(
            [&](auto expression) -> std::optional<runir::kr::features::Change<FeatureTag>>
            {
                const auto index = context.graph().index(expression);
                if (!context.exact(index))
                    return std::nullopt;
                return runir::kr::features::Change<FeatureTag>(&context.delta(index));
            },
            feature.feature());
    else
        return std::nullopt;
}


/// Compiled once per task kind in src/kr/description_logic/adaptors/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template bool inputs_bound<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>&);
extern template void bind_inputs<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>&);
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>&);
extern template bool inputs_bound<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>&);
extern template void bind_inputs<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>&);
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>&);
extern template bool inputs_bound<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>&);
extern template void bind_inputs<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>&);
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>&);
extern template bool inputs_bound<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>&);
extern template void bind_inputs<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>&);
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>&);

}  // namespace runir::kr::description_logic::adaptors

#endif
