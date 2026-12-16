// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The evaluation of the datalog features, instantiated once per task kind and mode (the extern lists in
// runir/kr/datalog/adaptors/semantics/evaluation.hpp).

#include "runir/kr/datalog/adaptors/semantics/evaluation.hpp"

namespace runir::kr::datalog::adaptors
{

template bool inputs_bound<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, Context&);
template void bind_inputs<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
template bool inputs_bound<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, Context&);
template void bind_inputs<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
template runir::kr::features::Value<runir::kr::description_logic::BooleanTag> evaluate<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
template std::optional<runir::kr::features::Change<runir::kr::description_logic::BooleanTag>> change<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
template bool inputs_bound<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, Context&);
template void bind_inputs<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
template runir::kr::features::Value<runir::kr::description_logic::NumericalTag> evaluate<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
template std::optional<runir::kr::features::Change<runir::kr::description_logic::NumericalTag>> change<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
template bool inputs_bound<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, Context&);
template void bind_inputs<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
template bool inputs_bound<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, Context&);
template void bind_inputs<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
template runir::kr::features::Value<runir::kr::description_logic::BooleanTag> evaluate<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
template std::optional<runir::kr::features::Change<runir::kr::description_logic::BooleanTag>> change<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
template bool inputs_bound<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, Context&);
template void bind_inputs<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
template runir::kr::features::Value<runir::kr::description_logic::NumericalTag> evaluate<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
template std::optional<runir::kr::features::Change<runir::kr::description_logic::NumericalTag>> change<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::datalog::adaptors
