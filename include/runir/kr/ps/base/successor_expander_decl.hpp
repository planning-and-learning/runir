// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_SUCCESSOR_EXPANDER_DECL_HPP_
#define RUNIR_KR_PS_BASE_SUCCESSOR_EXPANDER_DECL_HPP_

#include "runir/kr/ps/base/detail/rule_evaluators.hpp"
#include "runir/kr/ps/base/sketch_executor_data.hpp"
#include "runir/kr/ps/base/sketch_view.hpp"
#include "runir/kr/task_context.hpp"

#include <concepts>
#include <optional>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/environments/deterministic/successors/successor_view.hpp>
#include <tyr/planning/nodes/node_view.hpp>

namespace runir::kr::ps::base
{

template<tyr::TaskKind Kind, runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy = runir::kr::dl::semantics::DefaultEvaluationPolicy<Kind>>
class SuccessorExpander
{
private:
    runir::kr::TaskContext<Kind>* m_task_context;
    detail::RuleEvaluators<Kind, EvaluationPolicy> m_rules;

public:
    /// A successor as it emits it: registered in the task context's state repository, its label interned there.
    using Successor = tyr::planning::OwnedSuccessorBuilderView<tyr::DeterministicTag, Kind>;

    SuccessorExpander(runir::kr::TaskContext<Kind>& task_context, SketchView sketch) : m_task_context(&task_context), m_rules(task_context, sketch) {}

    auto& environment() noexcept { return m_rules.environment(); }

    /// The task context it expands in: its state repository stores the successors' nodes (Successor).
    [[nodiscard]] runir::kr::TaskContext<Kind>& task_context() const noexcept { return *m_task_context; }

    /// Call emit(successor, binding, rule) for each successor permitted by its first matching rule, `binding` its
    /// transition's action binding, interned.
    /// emit returning false or stop returning true ends enumeration; stop is also checked for rejected candidates.
    /// Increment statistics.num_generated for every generated successor, including rejected and duplicate targets.
    /// Return true if enumeration completed, false if stopped.
    /// Callbacks must not reenter this expander or its generator.
    template<std::predicate<const tyr::planning::OwnedSuccessorBuilderView<tyr::DeterministicTag, Kind>&, tyr::formalism::ActionRowView, RuleView> Emit,
             StopConcept Stop>
    bool for_each_successor(const tyr::planning::SharedStateBuilderView<Kind>& state, SketchSearchStatistics& statistics, const Emit& emit, const Stop& stop);

    std::optional<RuleView> matching_rule(const tyr::planning::SharedStateBuilderView<Kind>& source_state,
                                          const tyr::planning::SharedStateBuilderView<Kind>& target_state);
};

#ifndef RUNIR_HEADER_INSTANTIATION

extern template class SuccessorExpander<tyr::GroundTag>;
extern template class SuccessorExpander<tyr::LiftedTag>;

#endif

}  // namespace runir::kr::ps::base

#endif
