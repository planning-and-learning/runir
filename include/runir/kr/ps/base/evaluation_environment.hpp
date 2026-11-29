// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_EVALUATION_ENVIRONMENT_HPP_
#define RUNIR_KR_PS_BASE_EVALUATION_ENVIRONMENT_HPP_

#include "runir/kr/dl/semantics/evaluation_policy.hpp"
#include "runir/kr/dl/semantics/evaluation_storage.hpp"
#include "runir/kr/ps/base/repository.hpp"
#include "runir/kr/ps/base/sketch_view.hpp"
#include "runir/kr/ps/dl/transition_evaluation_context.hpp"
#include "runir/kr/task_context.hpp"

#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>

namespace runir::kr::ps::base
{

template<tyr::TaskKind Kind, runir::kr::dl::semantics::EvaluationPolicyConcept<Kind> EvaluationPolicy = runir::kr::dl::semantics::DefaultEvaluationPolicy<Kind>>
class EvaluationEnvironment
{
private:
    using StateDlContext = runir::kr::dl::semantics::StateEvaluationContext<Kind>;

    runir::kr::dl::semantics::Builder* m_dl_builder;
    runir::kr::dl::semantics::EvaluationStorage m_source_storage;
    runir::kr::dl::semantics::EvaluationStorage m_target_storage;
    EvaluationPolicy m_policy;

    static auto roots(SketchView sketch)
    {
        auto result = urd::Store<urd::sequence<runir::kr::dl::semantics::incremental::EvaluationRoot>> {};
        for (const auto feature : sketch.features<runir::kr::dl::BooleanTag>())
            result.emplace_back(std::visit([](auto concrete) { return concrete.feature(); }, feature.variant()));
        for (const auto feature : sketch.features<runir::kr::dl::NumericalTag>())
            result.emplace_back(std::visit([](auto concrete) { return concrete.feature(); }, feature.variant()));
        return result;
    }

public:
    EvaluationEnvironment(runir::kr::TaskContext<Kind>& task_context, SketchView sketch) :
        m_dl_builder(&task_context.dl_builder),
        m_source_storage(*task_context.dl_denotation_repository),
        m_target_storage(*task_context.dl_denotation_repository),
        m_policy(*task_context.search_context->task, roots(sketch))
    {
    }

    auto& get_dl_caches() noexcept { return m_source_storage.get_caches(); }

    auto& get_dl_target_caches() noexcept { return m_target_storage.get_caches(); }

    void reset_source() noexcept
    {
        m_source_storage.reset_dynamic();
        m_policy.reset_source();
    }

    void reset_target() noexcept
    {
        m_target_storage.reset_dynamic();
        m_policy.reset_target();
    }

    auto make_dl_context(tyr::planning::SharedStateBuilderView<Kind> state)
    { return m_policy.make_source_context(StateDlContext(std::move(state), *m_dl_builder, m_source_storage)); }

    auto make_dl_transition_context(tyr::planning::SharedStateBuilderView<Kind> source_state, tyr::planning::SharedStateBuilderView<Kind> target_state)
    {
        return make_evaluation_transition_context<BaseFamilyTag, Kind>(
            make_dl_context(std::move(source_state)),
            m_policy.make_target_context(StateDlContext(std::move(target_state), *m_dl_builder, m_target_storage)));
    }
};

}  // namespace runir::kr::ps::base

#endif
