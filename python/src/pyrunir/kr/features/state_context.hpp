// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_FEATURES_STATE_CONTEXT_HPP_
#define PYRUNIR_KR_FEATURES_STATE_CONTEXT_HPP_

#include <runir/kr/arithmetic/adaptors/semantics/evaluation.hpp>
#include <runir/kr/datalog/adaptors/semantics/evaluation.hpp>
#include <runir/kr/description_logic/semantics/state_evaluation_context.hpp>
#include <runir/kr/features/semantics/evaluation.hpp>
#include <runir/kr/features/semantics/state_evaluation_context.hpp>
#include <runir/kr/indexicals/adaptors/semantics/evaluation.hpp>
#include <runir/kr/measures/adaptors/semantics/evaluation.hpp>
#include <runir/kr/propositional/adaptors/semantics/evaluation.hpp>
#include <runir/kr/relational/adaptors/semantics/evaluation.hpp>

namespace runir::kr::python
{

/// A state's context in every feature language (FeatureLanguages' order), as Python holds it: GroundStateContext and
/// LiftedStateContext.
template<tyr::TaskKind Kind>
using StateContext = runir::kr::features::StateContext<Kind,
                                                       runir::kr::indexicals::adaptors::Context,
                                                       runir::kr::description_logic::semantics::StateEvaluationContext<Kind>,
                                                       runir::kr::relational::adaptors::Context<Kind>,
                                                       runir::kr::datalog::adaptors::Context,
                                                       runir::kr::measures::adaptors::Context,
                                                       runir::kr::arithmetic::adaptors::Context,
                                                       runir::kr::propositional::adaptors::Context<Kind>>;

}  // namespace runir::kr::python

#endif
