// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/description_logic/semantics/evaluation.hpp"
#include "runir/kr/description_logic/semantics/evaluation_detail.hpp"
#include "runir/kr/description_logic/semantics/evaluation_policy.hpp"
#include "runir/kr/description_logic/semantics/evaluation_context.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_view.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/description_logic/semantics/incremental/evaluation_decl.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <variant>

namespace runir::kr::description_logic::outputs
{

template<tyr::TaskKind Kind, runir::kr::features::FeatureTag Category, typename C, runir::kr::description_logic::semantics::EvaluationContextConcept<Kind> Context>
runir::kr::features::Value<Category> evaluate(urd::index_view<ConcreteFeature<Category>, C> feature, Context& context)
{
    using runir::kr::description_logic::semantics::evaluate;
    return std::visit([&](auto expression) -> runir::kr::features::Value<Category> { return evaluate<Kind>(expression, context); }, feature.expression());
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
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag Category, typename C, typename Context>
std::optional<runir::kr::features::Change<Category>> change(urd::index_view<ConcreteFeature<Category>, C> feature, Context& context)
{
    if constexpr (IsDeltaContext<Context>::value)
        return std::visit(
            [&](auto expression) -> std::optional<runir::kr::features::Change<Category>>
            {
                const auto index = context.graph().index(expression);
                if (!context.exact(index))
                    return std::nullopt;
                return runir::kr::features::Change<Category>(&context.delta(index));
            },
            feature.expression());
    else
        return std::nullopt;
}


/// Compiled once per task kind in src/kr/description_logic/outputs/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>&);
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>&);
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>&);
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>&);

}  // namespace runir::kr::description_logic::outputs

#endif
