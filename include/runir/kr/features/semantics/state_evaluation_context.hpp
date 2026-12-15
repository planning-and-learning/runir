// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_STATE_EVALUATION_CONTEXT_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_STATE_EVALUATION_CONTEXT_HPP_

#include "runir/kr/dl/semantics/evaluation_context.hpp"

namespace runir::kr::features
{

/// A state's evaluation context: one in which every feature language (FeatureLanguages) evaluates its features, over a
/// state, its goal, and the registers and arguments of an activation. Each language adds its own context concept here.
template<typename Context, typename Kind>
concept StateEvaluationContextConcept = runir::kr::dl::semantics::EvaluationContextConcept<Context, Kind>;

}  // namespace runir::kr::features

#endif
