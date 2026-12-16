// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_STORAGE_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_STORAGE_HPP_

#include "runir/kr/description_logic/semantics/denotation_caches.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/features/semantics/input_values.hpp"

namespace runir::kr::description_logic::semantics
{

/// Owns reusable static/dynamic result repositories and matching memoization.
class EvaluationStorage
{
    DenotationRepositoryPtr m_static_denotations;
    DenotationRepositoryPtr m_dynamic_denotations;
    DenotationCaches m_caches;
    /// The inputs of contexts made without bound inputs: bound as features read them (features::evaluate).
    runir::kr::features::InputValues m_inputs;

public:
    explicit EvaluationStorage(const DenotationRepository& prototype) :
        m_static_denotations(std::make_shared<DenotationRepository>(prototype.template pointer<tyr::formalism::Repository>())),
        m_dynamic_denotations(std::make_shared<DenotationRepository>(prototype.template pointer<tyr::formalism::Repository>()))
    {
    }

    EvaluationStorage(const EvaluationStorage&) = delete;
    EvaluationStorage& operator=(const EvaluationStorage&) = delete;
    EvaluationStorage(EvaluationStorage&&) = delete;
    EvaluationStorage& operator=(EvaluationStorage&&) = delete;
    ~EvaluationStorage() = default;

    auto& caches() noexcept { return m_caches; }

    [[nodiscard]] const auto& caches() const noexcept { return m_caches; }

    auto& denotation_repository(bool is_static) noexcept { return *(is_static ? m_static_denotations : m_dynamic_denotations); }

    [[nodiscard]] const auto& denotation_repository(bool is_static) const noexcept { return *(is_static ? m_static_denotations : m_dynamic_denotations); }

    runir::kr::features::InputValues& inputs() noexcept { return m_inputs; }

    void reset_dynamic() noexcept
    {
        m_inputs.clear();
        m_caches.reset_dynamic();
        m_dynamic_denotations->reset();
    }

    void reset_all() noexcept
    {
        m_inputs.clear();
        m_caches.reset_all();
        m_dynamic_denotations->reset();
        m_static_denotations->reset();
    }
};

}  // namespace runir::kr::description_logic::semantics

#endif
