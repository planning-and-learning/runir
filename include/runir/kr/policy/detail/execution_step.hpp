// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DETAIL_EXECUTION_STEP_HPP_
#define RUNIR_KR_POLICY_DETAIL_EXECUTION_STEP_HPP_

#include "runir/datasets/state_graph.hpp"
#include "runir/kr/declarations.hpp"
#include "runir/kr/dl/semantics/denotation_view.hpp"
#include "runir/kr/policy/execution_storage.hpp"
#include "runir/kr/policy/execution_view.hpp"
#include "runir/kr/policy/program_executor_data.hpp"
#include "runir/kr/policy/labeled_node.hpp"
#include "runir/kr/policy/program_step.hpp"
#include "runir/kr/policy/rule_evaluator_concepts.hpp"
#include "runir/kr/policy/rule_view.hpp"
#include "runir/kr/policy/rule_variant_view.hpp"
#include "runir/kr/task_context.hpp"

#include <concepts>
#include <cstddef>
#include <optional>
#include <ranges>
#include <tyr/planning/environments/deterministic/successors/successor_view.hpp>
#include <tyr/planning/nodes/node_view.hpp>
#include <urd/repr/slots/slots.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace runir::kr::policy::detail
{

template<tyr::TaskKind Kind, ExecutionStorageConcept<Kind> Storage>
policy::ProgramStep<Kind, StorageStoredState<Storage>>
make_step(policy::ProgramOutcome status, StorageStoredState<Storage> state, const runir::kr::TaskContextPtr<Kind>& task_context)
{ return policy::ProgramStep<Kind, StorageStoredState<Storage>>(status, std::move(state), task_context); }

template<tyr::TaskKind Kind, ExecutionStorageConcept<Kind> Storage>
policy::ProgramStep<Kind, StorageStoredState<Storage>>
applied(StorageStoredState<Storage> state, RuleVariantView rule, const runir::kr::TaskContextPtr<Kind>& task_context)
{
    auto step = make_step<Kind, Storage>(policy::ProgramOutcome::APPLIED, std::move(state), task_context);
    step.rule = rule;
    return step;
}

/// The step of `rule` to a planning successor, unless its module's histories reject it (a concept rule's also requires
/// progress: next_histories).
template<tyr::TaskKind Kind,
         ExecutionStorageConcept<Kind> Storage,
         tyr::planning::StateBuilderViewConcept<Kind> PlanningState,
         runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy,
         urd::ViewOf<ProgramState<Kind>> S,
         typename PlanningNode>
auto planning_step(policy::RuleEvaluationContext<Kind, Storage, PlanningState, EvaluationPolicy>& context,
                   S state,
                   const policy::LabeledNode<Kind, PlanningNode>& successor,
                   RuleVariantView rule,
                   MemoryStateView memory_state)
{
    using Step = policy::ProgramStep<Kind, StorageStoredState<Storage>>;
    const auto& task_context = *context.task_context;
    const auto histories = context.planning_histories(state, successor, std::holds_alternative<RuleView<CruleTag>>(rule.variant()));
    if (!histories)
        return std::optional<Step>();
    auto target = urd::visit_view(state.module_state(),
                                  [&](const auto& module_)
                                  {
                                      return context.storage->store(successor.node().state().unpack(),
                                                                    module_.mod(),
                                                                    memory_state,
                                                                    module_.registers(),
                                                                    module_.arguments(),
                                                                    *histories,
                                                                    call_stack(state));
                                  });
    auto step = applied<Kind, Storage>(std::move(target), rule, task_context);
    if constexpr (policy::PackableSuccessor<policy::LabeledNode<Kind, PlanningNode>, tyr::planning::StateRepository<Kind>>)
        step.planning_successor = successor.pack(*task_context->search_context->state_repository);
    step.state_transition = urd::data<datasets::StateGraphEdgeLabel> { successor.label(), static_cast<ygg::float_t>(1) };
    return std::optional<Step>(std::move(step));
}

/// Retains candidate bindings while child evaluations clear their denotation caches.
/// The expander owns the binding pool and must outlive the choice in every memorization mode.
template<runir::kr::dl::CategoryTag Category>
struct Choice
{
private:
    urd::unique_slot_ptr<runir::kr::dl::semantics::DenotationElementViewList<Category>> m_bindings;
    RuleVariantView m_rule;
    size_t m_position = 0;

public:
    template<typename Denotation>
        requires std::ranges::input_range<Denotation>
                     && std::same_as<std::ranges::range_value_t<Denotation>, runir::kr::dl::semantics::DenotationElementView<Category>>
    Choice(RuleVariantView rule_, Denotation denotation, urd::Store<urd::slots<runir::kr::dl::semantics::DenotationElementViewList<Category>>>& pool) :
        m_bindings(pool.make_unique()),
        m_rule(rule_)
    {
        m_bindings->clear();
        for (const auto binding : denotation)
            m_bindings->push_back(binding);
    }

    [[nodiscard]] RuleVariantView rule() const noexcept { return m_rule; }

    runir::kr::dl::semantics::DenotationElementViewList<Category>& bindings() noexcept { return *m_bindings; }

    [[nodiscard]] const runir::kr::dl::semantics::DenotationElementViewList<Category>& bindings() const noexcept { return *m_bindings; }

    [[nodiscard]] bool exhausted() const noexcept { return m_position == bindings().size(); }

    [[nodiscard]] const auto& current() const { return bindings().at(m_position); }

    void advance() noexcept { ++m_position; }

    [[nodiscard]] bool has_alternatives() const noexcept { return bindings().size() > 1; }

    [[nodiscard]] size_t count() const noexcept { return bindings().size(); }
};

}  // namespace runir::kr::policy::detail

#endif
