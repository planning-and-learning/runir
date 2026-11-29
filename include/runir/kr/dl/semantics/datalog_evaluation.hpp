// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_DATALOG_EVALUATION_HPP_
#define RUNIR_KR_DL_SEMANTICS_DATALOG_EVALUATION_HPP_

#include "runir/kr/dl/semantics/datalog_feature.hpp"
#include "runir/kr/dl/semantics/evaluation_decl.hpp"
#include "runir/kr/dl/semantics/state_evaluation_context.hpp"

#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::dl::semantics::detail
{

/// q_head in full evaluation: the program is evaluated once per state for all its heads (DatalogFeature), and the
/// head's rows are copied into the query's columns.
template<tyr::TaskKind Kind, StateEvaluationContextConcept<Kind> Context, typename C>
void on_demand_head(urd::index_view<Query<QueryHeadTag>, C> constructor, Context& context, ygg::FreeScratchRelation& result)
{
    const auto program = constructor.program();
    auto& workspace = context.get_workspace();
    auto& feature = workspace.get_datalog_feature(context.get_state().formalism_repository(),
                                                  constructor.context(),
                                                  program.index().value,
                                                  [&] { return make_datalog_feature(workspace.get_scratch(), program); });
    auto& caches = context.get_caches();
    if (caches.find_program(program.is_static(), program) != feature.generation)
    {
        auto children = context.child_context();
        auto inputs = urd::Store<urd::sequence<QueryDenotationView>>();
        for (const auto input : program.inputs())
            inputs.push_back(evaluate<Kind>(input, children));
        feature.evaluator.evaluate(inputs);
        caches.insert_program(program.is_static(), program, ++feature.generation);
    }
    const auto head = feature.evaluator.get_result(feature.output(constructor.relation().index()));
    for (const auto& held : head.rows())
        ygg::with_values(held, [&](const auto& values) { result.insert(values); });
}

}  // namespace runir::kr::dl::semantics::detail

#endif
