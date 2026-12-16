// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The evaluation of the relational features, instantiated once per task kind and mode (the extern lists in
// runir/kr/relational/outputs/semantics/evaluation.hpp).

#include "runir/kr/relational/outputs/semantics/evaluation.hpp"

namespace runir::kr::relational::outputs
{

template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
template runir::kr::features::Value<runir::kr::features::NumericalTag> evaluate<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
template std::optional<runir::kr::features::Change<runir::kr::features::NumericalTag>> change<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
template void enter_leaf<tyr::GroundTag>(Leaf&, const Context<tyr::GroundTag>&);
template class Context<tyr::GroundTag>;
template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
template runir::kr::features::Value<runir::kr::features::NumericalTag> evaluate<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
template std::optional<runir::kr::features::Change<runir::kr::features::NumericalTag>> change<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
template void enter_leaf<tyr::LiftedTag>(Leaf&, const Context<tyr::LiftedTag>&);
template class Context<tyr::LiftedTag>;
template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::relational::outputs
