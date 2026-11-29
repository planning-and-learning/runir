// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_EVALUATORS_ARGUMENT_HPP_
#define RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_EVALUATORS_ARGUMENT_HPP_

#include "runir/kr/dl/datas.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/semantics/evaluation.hpp"
#include "runir/kr/dl/semantics/incremental/declarations.hpp"
#include "runir/kr/dl/semantics/incremental/delta.hpp"
#include "runir/kr/dl/semantics/incremental/detail/denotation_state.hpp"
#include "runir/kr/dl/semantics/state_evaluation_context.hpp"

namespace runir::kr::dl::semantics::incremental::detail
{

template<tyr::TaskKind Kind, CategoryTag Category>
struct ArgumentEvaluator
{
    ArgumentIdentifier<Category> identifier;
    DenotationState<Category> value;

    explicit ArgumentEvaluator(ArgumentIdentifier<Category> identifier_) : identifier(identifier_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context& context)
    { value.assign(argument_value(context, identifier), graph.records(), graph.denotations()); }

    void update(EvaluationGraph<Kind>&, const Delta&, runir::kr::database::Workspace&) {}
};

}  // namespace runir::kr::dl::semantics::incremental::detail

#endif
