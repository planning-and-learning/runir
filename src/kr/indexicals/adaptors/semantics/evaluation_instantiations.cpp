// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The evaluation of the indexicals features, instantiated once per task kind and mode (the extern lists in
// runir/kr/indexicals/adaptors/semantics/evaluation.hpp).

#include "runir/kr/indexicals/adaptors/semantics/evaluation.hpp"

namespace runir::kr::indexicals::adaptors
{

template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
template runir::kr::features::Value<runir::kr::features::BooleanTag> evaluate<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
template std::optional<runir::kr::features::Change<runir::kr::features::BooleanTag>> change<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
template runir::kr::features::Value<runir::kr::features::NumericalTag> evaluate<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
template std::optional<runir::kr::features::Change<runir::kr::features::NumericalTag>> change<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
template runir::kr::features::Value<runir::kr::features::BooleanTag> evaluate<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
template std::optional<runir::kr::features::Change<runir::kr::features::BooleanTag>> change<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
template runir::kr::features::Value<runir::kr::features::NumericalTag> evaluate<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
template std::optional<runir::kr::features::Change<runir::kr::features::NumericalTag>> change<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::indexicals::adaptors
