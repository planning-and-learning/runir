// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_FEATURES_STATE_CONTEXT_HPP_
#define PYRUNIR_KR_FEATURES_STATE_CONTEXT_HPP_

#include <runir/kr/arithmetic/outputs/semantics/evaluation.hpp>
#include <runir/kr/datalog/outputs/semantics/evaluation.hpp>
#include <runir/kr/description_logic/semantics/state_evaluation_context.hpp>
#include <runir/kr/features/semantics/evaluation.hpp>
#include <runir/kr/features/semantics/state_evaluation_context.hpp>
#include <runir/kr/indexicals/outputs/semantics/evaluation.hpp>
#include <runir/kr/measures/outputs/semantics/evaluation.hpp>
#include <runir/kr/propositional/outputs/semantics/evaluation.hpp>
#include <runir/kr/relational/outputs/semantics/evaluation.hpp>

namespace runir::kr::python
{

/// A state's context in every feature language (FeatureLanguages' order), as Python holds it: GroundStateContext and
/// LiftedStateContext.
template<tyr::TaskKind Kind>
using StateContext = runir::kr::features::StateContext<Kind,
                                                       runir::kr::indexicals::outputs::Context,
                                                       runir::kr::description_logic::semantics::StateEvaluationContext<Kind>,
                                                       runir::kr::relational::outputs::Context<Kind>,
                                                       runir::kr::datalog::outputs::Context,
                                                       runir::kr::measures::outputs::Context,
                                                       runir::kr::arithmetic::outputs::Context,
                                                       runir::kr::propositional::outputs::Context<Kind>>;

}  // namespace runir::kr::python

#endif
