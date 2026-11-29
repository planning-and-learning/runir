// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_ICP_DETAIL_RULE_EVALUATION_LOAD_HPP_
#define RUNIR_KR_PS_ICP_DETAIL_RULE_EVALUATION_LOAD_HPP_

#include "runir/kr/ps/icp/detail/rule_evaluation/context.hpp"
#include "runir/kr/ps/rule_evaluator_concepts.hpp"

#include <utility>

namespace runir::kr::ps::icp::detail
{

template<tyr::TaskKind Kind, runir::kr::dl::CategoryTag Category>
class RuleEvaluator<Kind, LoadTag<Category>>
{
    RuleView<LoadTag<Category>> m_rule;
    RuleVariantView m_variant;

public:
    RuleEvaluator(TaskContext<Kind>&, RuleView<LoadTag<Category>> rule, RuleVariantView variant) : m_rule(rule), m_variant(variant) {}

    [[nodiscard]] auto get_rule() const noexcept { return m_rule; }

    template<runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy, EmitConcept<ProgramStep<IcpFamilyTag, Kind>> Emit, StopConcept Stop>
    bool emit(runir::kr::ps::RuleEvaluationContext<IcpFamilyTag, Kind, void, tyr::planning::SharedStateBuilderView<Kind>, EvaluationPolicy>& context,
              ProgramStateView<Kind> source,
              const Emit& output,
              const Stop& stop) const
    {
        if (stop())
            return false;
        const auto memory = source.memory_state();
        const auto required_memory = m_rule.source();
        if (&memory.context() != &required_memory.context() || memory != required_memory)
            return true;
        using Registers = runir::kr::dl::semantics::RegisterValues;
        auto& workspace = *context.workspace;
        const auto& task = workspace.get_task_context();
        auto& environment = workspace.get_environment();
        auto source_context = context.make_dl_context(source);
        if (!runir::kr::ps::all_compatible<Kind, IcpFamilyTag>(m_rule.conditions(), source_context))
            return true;
        const auto denotation = evaluate<Kind>(m_rule.feature(), source_context);
        if (std::ranges::empty(denotation.views()))
        {
            auto step = ProgramStep<IcpFamilyTag, Kind>(ProgramOutcome::FAILURE, source, task);
            step.rule = m_variant;
            return output(std::move(step));
        }
        auto registers = task->dl_builder.template scratch<Registers>();
        for (const auto value : denotation.views())
        {
            if (stop())
                return false;
            runir::kr::dl::semantics::assign(*registers, source.registers());
            runir::kr::dl::semantics::assign_register(*registers, m_rule.slot().identifier(), value);
            const auto target_registers = task->dl_denotation_repository->insert(*registers).first;
            environment.reset_target();
            auto transition = context.make_dl_transition_context(source, target_registers);
            if (!runir::kr::ps::all_compatible<Kind, IcpFamilyTag>(m_rule.effects(), transition))
                continue;
            const auto histories = workspace.update_histories(source, transition, std::nullopt, stop);
            if (!histories)
                continue;
            auto target = urd::data<ProgramState<Kind>>(source.program().index(),
                                                        m_rule.target().index(),
                                                        target_registers.index(),
                                                        histories->index(),
                                                        source.state().pack().index());
            auto step = ProgramStep<IcpFamilyTag, Kind>(ProgramOutcome::APPLIED, workspace.intern(target), task);
            step.rule = m_variant;
            if (!output(std::move(step)))
                return false;
        }
        return !stop();
    }
};

}  // namespace runir::kr::ps::icp::detail

#endif
