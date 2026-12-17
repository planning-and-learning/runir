// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_EVALUATION_IMPL_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_EVALUATION_IMPL_HPP_

#include "runir/kr/description_logic/semantics/incremental/evaluation_detail.hpp"
#include "runir/kr/description_logic/semantics/incremental/evaluation_decl.hpp"

namespace runir::kr::description_logic::semantics::incremental
{

/// Defined out of class so that only the library destroys the evaluation nodes and their evaluators.
template<tyr::TaskKind Kind>
EvaluationGraph<Kind>::~EvaluationGraph() = default;

template<tyr::TaskKind Kind>
IncrementalEvaluation<Kind>::~IncrementalEvaluation() = default;

template<tyr::TaskKind Kind>
EvaluationGraph<Kind>::EvaluationGraph(EvaluationGraph&&) noexcept = default;

template<tyr::TaskKind Kind>
EvaluationGraph<Kind>& EvaluationGraph<Kind>::operator=(EvaluationGraph&&) noexcept = default;

template<tyr::TaskKind Kind>
size_t EvaluationGraph<Kind>::node_count() const noexcept
{ return m_nodes.size(); }

template<tyr::TaskKind Kind>
template<CategoryTag Category>
[[nodiscard]] DenotationBuilderView<Category> EvaluationGraph<Kind>::result(EvaluationIndex<Category> index) const
{ return node(index).result(denotations()); }

template<tyr::TaskKind Kind>
template<ConceptOrRoleTag Category>
[[nodiscard]] const features::incremental::Delta<Category>& EvaluationGraph<Kind>::change(EvaluationIndex<Category> index) const
{ return node(index).delta(); }

template<tyr::TaskKind Kind>
template<ConceptOrRoleTag Category>
[[nodiscard]] size_t EvaluationGraph<Kind>::cardinality(EvaluationIndex<Category> index) const
{ return node(index).size(); }

template<tyr::TaskKind Kind>
template<CategoryTag Category>
[[nodiscard]] EvaluationIndex<Category> EvaluationGraph<Kind>::index(ConstructorView<Category> expression) const
{
    if (const auto index = find_node(expression))
        return *index;
    throw std::invalid_argument("Incremental evaluation: expression is not prepared in this graph.");
}

template<tyr::TaskKind Kind>
template<CategoryTag Category>
[[nodiscard]] std::optional<EvaluationIndex<Category>> EvaluationGraph<Kind>::find_node(ConstructorView<Category> expression) const
{
    const auto& nodes = std::get<FeatureNodeIndices<Category>>(m_feature_nodes);
    const auto it = nodes.find(expression);
    return it != nodes.end() ? std::optional(it->second) : std::nullopt;
}

template<tyr::TaskKind Kind>
EvaluationGraph<Kind>::EvaluationGraph(const tyr::planning::Task<Kind>& task, std::span<const EvaluationRoot> roots) :
    m_denotations(std::make_unique<DenotationRepository>(task.repository()))
{
    m_set_workspace.initialize(ygg::to_uint_t(task.task().num_objects()), *m_records, *m_denotations);
    for (const auto& root : roots)
        std::visit([&](auto expression) { prepare(expression); }, root);
}

template<tyr::TaskKind Kind>
template<CategoryTag Category>
EvaluationIndex<Category> EvaluationGraph<Kind>::prepare(ConstructorView<Category> expression)
{
    if (const auto existing = find_node(expression))
        return *existing;
    // Construct locally: preparing children may relocate m_nodes.
    auto builder = detail::GraphBuilder<Kind>(*this);
    auto prepared = detail::FeatureNode<Kind, Category>(expression, builder);
    const auto index = EvaluationIndex<Category>(ygg::to_uint_t(m_nodes.size()));
    m_nodes.emplace_back(std::move(prepared));
    std::get<FeatureNodeIndices<Category>>(m_feature_nodes).emplace(expression, index);
    return index;
}

template<tyr::TaskKind Kind>
template<StateEvaluationContextConcept<Kind> Context>
void IncrementalEvaluation<Kind>::demand(ygg::uint_t index, Context& context, const StateDelta* delta, runir::kr::relational::Workspace* workspace)
{
    if (m_nodes.at(index).epoch == m_epoch)
        return;
    std::visit(
        [&](auto& evaluator)
        {
            // Finish children before borrowing the shared operation workspace.
            auto children_exact = true;
            for (const auto child : evaluator.get_dependencies())
            {
                demand(child, context, delta, workspace);
                children_exact = children_exact && m_nodes[child].has_delta;
            }
            auto& node = m_nodes[index];
            const auto updatable = delta && node.epoch != 0 && node.epoch + 1 == m_epoch && children_exact;
            node = NodeState {};
            const auto updated = updatable && evaluator.update(m_graph, *delta, *workspace);
            if (!updated)
                evaluator.initialize(m_graph, context);
            node = NodeState { m_epoch, updated };
        },
        m_graph.m_nodes[index]);
}

}  // namespace runir::kr::description_logic::semantics::incremental

#endif
