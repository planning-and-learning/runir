// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_EVALUATORS_FILLERS_HPP_
#define RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_EVALUATORS_FILLERS_HPP_

#include "runir/kr/dl/datas.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/semantics/evaluation.hpp"
#include "runir/kr/dl/semantics/incremental/declarations.hpp"
#include "runir/kr/dl/semantics/incremental/delta.hpp"
#include "runir/kr/dl/semantics/incremental/detail/denotation_state.hpp"
#include "runir/kr/dl/semantics/incremental/detail/set_operations.hpp"
#include "runir/kr/dl/semantics/state_evaluation_context.hpp"

namespace runir::kr::dl::semantics::incremental::detail
{

template<tyr::TaskKind Kind>
struct FillersEvaluator
{
    EvaluationIndex<RoleTag> role;
    ConceptView<RoleFillersTag> expression;
    DenotationState<ConceptTag> value;

    FillersEvaluator(EvaluationIndex<RoleTag> role_, ConceptView<RoleFillersTag> expression_) : role(role_), expression(expression_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    { initialize_set(RoleFillersTag {}, value, graph.result(role), graph.change(role), expression.objects(), graph.set_workspace()); }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::database::Workspace&)
    { update_set(RoleFillersTag {}, value, graph.result(role), graph.change(role), expression.objects(), graph.set_workspace()); }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

#endif
