// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_DETAIL_SUCCESSOR_EXPANDER_IMPL_HPP_
#define RUNIR_KR_PS_BASE_DETAIL_SUCCESSOR_EXPANDER_IMPL_HPP_

#include "runir/kr/ps/base/successor_expander_decl.hpp"

#include <functional>
#include <optional>
#include <stdexcept>
#include <tyr/planning/environments/deterministic/successors/successor_builder.hpp>
#include <tyr/planning/nodes/node_builder.hpp>
#include <tyr/planning/environments/deterministic/successors/successor_view.hpp>
#include <tyr/planning/nodes/node_view.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/successors/successor_generator.hpp>
#include <tyr/planning/successors/successor_generator_concepts.hpp>

namespace runir::kr::ps::base
{

template<tyr::TaskKind Kind, runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy>
template<std::predicate<const tyr::planning::OwnedSuccessorBuilderView<tyr::DeterministicTag, Kind>&, tyr::formalism::ActionRowView, RuleView> Emit,
         StopConcept Stop>
bool SuccessorExpander<Kind, EvaluationPolicy>::for_each_successor(const tyr::planning::SharedStateBuilderView<Kind>& state,
                                                                   SketchSearchStatistics& statistics,
                                                                   const Emit& emit,
                                                                   const Stop& stop)
{
    if (stop())
        return false;

    // All candidates share the source state, so its dynamic features are cached for this expansion.
    m_rules.begin_source();
    auto& search_context = *m_task_context->search_context;
    auto& generator = *search_context.successor_generator;
    auto& repository = *search_context.state_repository;
    // The source is registered: its node holds its key. Policy expansion carries no path metric.
    const auto node = tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::keyed_node<Kind>(state.pack().index(), 0), &repository);
    // Each successor is generated from the enumeration's evaluation (a generator holds one at a time).
    const auto actions = generator.applicable_actions(node);

    const auto visit_binding = [&](tyr::planning::ActionBindingView<Kind> binding)
    {
        if (stop())
            return false;
        auto generated = tyr::planning::SuccessorBuilder<tyr::DeterministicTag, Kind> {};
        auto reached = repository.state_builder();
        reached->parent = state;
        urd::builder_of(generated.node, repository.builders()).state = std::move(reached);
        if (!generator.generate_successor(actions, binding, repository, generated))
            throw std::invalid_argument("SuccessorExpander: an applicable binding's transition cannot happen in the node's state.");
        repository.find(generated);
        search_context.axiom_evaluator->extend(generated, repository);
        const auto successor = Successor(repository.insert(generated), &repository);
        ++statistics.num_generated;

        const auto rule = m_rules.matching_rule(state, successor.node().state().unpack(), stop);
        if (stop())
            return false;
        if (!rule)
            return true;
        if constexpr (std::same_as<Kind, tyr::GroundTag>)
            return emit(successor, binding, *rule);
        else
            return emit(successor, search_context.task->repository()->insert(binding, search_context.builder).first, *rule);
    };

    return generator.for_each_applicable_action_binding(actions, std::ref(visit_binding));
}

template<tyr::TaskKind Kind, runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy>
std::optional<RuleView> SuccessorExpander<Kind, EvaluationPolicy>::matching_rule(const tyr::planning::SharedStateBuilderView<Kind>& source_state,
                                                                                 const tyr::planning::SharedStateBuilderView<Kind>& target_state)
{
    m_rules.begin_source();
    return m_rules.matching_rule(source_state, target_state, [] { return false; });
}

}  // namespace runir::kr::ps::base

#endif
