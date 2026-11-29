// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_EVALUATORS_NUMBER_RESTRICTION_HPP_
#define RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_EVALUATORS_NUMBER_RESTRICTION_HPP_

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

template<tyr::TaskKind Kind, typename Tag>
struct NumberRestrictionEvaluator
{
    EvaluationIndex<RoleTag> role;
    ygg::uint_t threshold;
    DenotationState<ConceptTag> value;

    NumberRestrictionEvaluator(EvaluationIndex<RoleTag> role_, ygg::uint_t threshold_) : role(role_), threshold(threshold_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    { initialize_set(Tag {}, value, graph.result(role), graph.change(role), threshold, graph.set_workspace()); }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::database::Workspace&)
    { update_set(Tag {}, value, graph.result(role), graph.change(role), threshold, graph.set_workspace()); }
};

template<tyr::TaskKind Kind, typename Tag>
struct QualifiedNumberRestrictionEvaluator
{
    EvaluationIndex<RoleTag> role;
    EvaluationIndex<ConceptTag> qualifier;
    ygg::uint_t threshold;
    DenotationState<ConceptTag> value;

    QualifiedNumberRestrictionEvaluator(EvaluationIndex<RoleTag> role_, EvaluationIndex<ConceptTag> qualifier_, ygg::uint_t threshold_) :
        role(role_),
        qualifier(qualifier_),
        threshold(threshold_)
    {
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    {
        initialize_set(Tag {},
                       value,
                       graph.result(role),
                       graph.change(role),
                       graph.result(qualifier),
                       graph.change(qualifier),
                       threshold,
                       graph.set_workspace());
    }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::database::Workspace&)
    { update_set(Tag {}, value, graph.result(role), graph.change(role), graph.result(qualifier), graph.change(qualifier), threshold, graph.set_workspace()); }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

#endif
