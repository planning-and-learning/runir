// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_EVALUATORS_NONEMPTY_HPP_
#define RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_EVALUATORS_NONEMPTY_HPP_

#include "runir/kr/dl/datas.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/semantics/evaluation.hpp"
#include "runir/kr/dl/semantics/incremental/declarations.hpp"
#include "runir/kr/dl/semantics/incremental/delta.hpp"
#include "runir/kr/dl/semantics/incremental/detail/denotation_state.hpp"
#include "runir/kr/dl/semantics/state_evaluation_context.hpp"

#include <variant>

namespace runir::kr::dl::semantics::incremental::detail
{

template<tyr::TaskKind Kind>
struct NonemptyEvaluator
{
    std::variant<EvaluationIndex<ConceptTag>, EvaluationIndex<RoleTag>, QueryEvaluationIndex> child;
    DenotationState<BooleanTag> value;

    explicit NonemptyEvaluator(std::variant<EvaluationIndex<ConceptTag>, EvaluationIndex<RoleTag>, QueryEvaluationIndex> child_) : child(child_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    {
        value.set(std::visit([&](auto index) { return graph.nonempty(index); }, child));
    }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::database::Workspace&)
    {
        value.set(std::visit(
            [&](auto index)
            {
                const auto [added, removed] = graph.change(index).change();
                if (change_size(added) != 0)
                    return true;
                if (change_size(removed) == 0)
                    return value.get_value();
                return graph.nonempty(index);
            },
            child));
    }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

#endif
