// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_EVALUATORS_COUNT_HPP_
#define RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_EVALUATORS_COUNT_HPP_

#include "runir/kr/dl/datas.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/semantics/detail/evaluation_helpers.hpp"
#include "runir/kr/dl/semantics/evaluation.hpp"
#include "runir/kr/dl/semantics/incremental/declarations.hpp"
#include "runir/kr/dl/semantics/incremental/delta.hpp"
#include "runir/kr/dl/semantics/incremental/detail/denotation_state.hpp"
#include "runir/kr/dl/semantics/state_evaluation_context.hpp"

#include <cstddef>
#include <variant>

namespace runir::kr::dl::semantics::incremental::detail
{

template<tyr::TaskKind Kind>
struct CountEvaluator
{
    std::variant<EvaluationIndex<ConceptTag>, EvaluationIndex<RoleTag>, QueryEvaluationIndex> child;
    DenotationState<NumericalTag> value;

    explicit CountEvaluator(std::variant<EvaluationIndex<ConceptTag>, EvaluationIndex<RoleTag>, QueryEvaluationIndex> child_) : child(child_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    {
        value.set(ygg::to_uint_t(std::visit([&](auto index) { return graph.cardinality(index); }, child)));
    }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::database::Workspace&)
    {
        value.set(std::visit(
            [&](auto index)
            {
                const auto [added, removed] = graph.change(index).change();
                // The numerical result retains the count; only net membership changes are needed.
                const auto remaining = static_cast<size_t>(value.get_value()) - change_size(removed);
                return ygg::to_uint_t(remaining + change_size(added));
            },
            child));
    }
};

/// n_value: the least value in the one column of the child query, read anew from its result when its rows change.
template<tyr::TaskKind Kind>
struct ValueEvaluator
{
    QueryEvaluationIndex child;
    DenotationState<NumericalTag> value;

    explicit ValueEvaluator(QueryEvaluationIndex child_) : child(child_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    { value.set(semantics::detail::least_value(graph.result(child))); }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::database::Workspace&)
    {
        const auto [added, removed] = graph.change(child).change();
        if (!added.rows().empty() || !removed.rows().empty())
            value.set(semantics::detail::least_value(graph.result(child)));
    }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

#endif
