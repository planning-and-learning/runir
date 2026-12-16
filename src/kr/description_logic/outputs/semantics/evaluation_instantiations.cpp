// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The evaluation of the description logic features, instantiated once per task kind and mode (the extern lists in
// runir/kr/description_logic/outputs/semantics/evaluation.hpp, runir/kr/description_logic/outputs/semantics/language_evaluation.hpp).

#include "runir/kr/description_logic/outputs/semantics/evaluation.hpp"
#include "runir/kr/description_logic/outputs/semantics/language_evaluation.hpp"

namespace runir::kr::description_logic::outputs
{

template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>&);
template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>&);
template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>&);
template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>&);
template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>&);
template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>&);
template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>&);
template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>&);
template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::description_logic::outputs
