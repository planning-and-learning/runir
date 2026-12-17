// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_TESTS_INCREMENTAL_ROOT_EVALUATORS_HPP_
#define RUNIR_TESTS_INCREMENTAL_ROOT_EVALUATORS_HPP_

#include <runir/kr/description_logic/semantics/incremental/evaluation.hpp>

namespace runir::tests
{

/// The root of a one-root IncrementalEvaluation in one entered state; stale once its evaluator enters another state.
template<tyr::TaskKind Kind, kr::description_logic::CategoryTag Category, kr::description_logic::semantics::StateEvaluationContextConcept<Kind> Context>
struct RootState
{
    kr::description_logic::semantics::incremental::StateEvaluation<Kind, Context> state;
    kr::description_logic::semantics::incremental::EvaluationIndex<Category> root;

    auto result() { return state.evaluate(root); }

    const auto& delta()
        requires kr::description_logic::ConceptOrRoleTag<Category>
    { return state.delta(root); }

    size_t size()
        requires kr::description_logic::ConceptOrRoleTag<Category>
    { return state.size(root); }

    bool changed()
        requires runir::kr::features::BooleanOrNumericalTag<Category>
    { return state.changed(root); }
};

/// The root of a one-root IncrementalEvaluation, evaluated eagerly in each entered state.
template<tyr::TaskKind Kind, kr::description_logic::CategoryTag Category>
class RootEvaluator
{
    kr::description_logic::semantics::incremental::IncrementalEvaluation<Kind> m_evaluation;
    kr::description_logic::semantics::incremental::EvaluationIndex<Category> m_root;

    template<kr::description_logic::semantics::StateEvaluationContextConcept<Kind> Context>
    RootState<Kind, Category, Context> evaluated(kr::description_logic::semantics::incremental::StateEvaluation<Kind, Context> state)
    {
        auto result = RootState<Kind, Category, Context> { std::move(state), m_root };
        (void) result.result();
        return result;
    }

public:
    RootEvaluator(const tyr::planning::Task<Kind>& task, kr::description_logic::ConstructorView<Category> expression) :
        m_evaluation(task, { expression }),
        m_root(m_evaluation.graph().index(expression))
    {
    }

    /// Enters the state of `context` unrelated to the previous one.
    template<kr::description_logic::semantics::StateEvaluationContextConcept<Kind> Context>
    RootState<Kind, Category, Context> initialize(const Context& context)
    { return evaluated(m_evaluation.enter(context)); }

    /// Enters the state of `context`, reached from the previous one by `delta`. The root is updated from the delta if
    /// it can be, otherwise initialized; its delta() / changed() throw std::logic_error in the latter case.
    template<kr::description_logic::semantics::StateEvaluationContextConcept<Kind> Context>
    RootState<Kind, Category, Context>
    update(const Context& context, const kr::description_logic::semantics::incremental::StateDelta& delta, runir::kr::relational::Workspace& workspace)
    { return evaluated(m_evaluation.enter(context, delta, workspace)); }
};

}  // namespace runir::tests

#endif
