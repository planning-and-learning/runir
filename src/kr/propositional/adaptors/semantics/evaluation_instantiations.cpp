// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The evaluation of the propositional features, instantiated once per task kind and mode (the extern lists in
// runir/kr/propositional/adaptors/semantics/evaluation.hpp).

#include "runir/kr/propositional/adaptors/semantics/evaluation.hpp"

namespace runir::kr::propositional::adaptors
{

template bool inputs_bound<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, Context<tyr::GroundTag>&);
template void bind_inputs<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context<tyr::GroundTag>&);
template runir::kr::features::Value<runir::kr::description_logic::BooleanTag> evaluate<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
template std::optional<runir::kr::features::Change<runir::kr::description_logic::BooleanTag>> change<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
template class Context<tyr::GroundTag>;
template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
template bool inputs_bound<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, Context<tyr::LiftedTag>&);
template void bind_inputs<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context<tyr::LiftedTag>&);
template runir::kr::features::Value<runir::kr::description_logic::BooleanTag> evaluate<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
template std::optional<runir::kr::features::Change<runir::kr::description_logic::BooleanTag>> change<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
template class Context<tyr::LiftedTag>;
template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::propositional::adaptors
