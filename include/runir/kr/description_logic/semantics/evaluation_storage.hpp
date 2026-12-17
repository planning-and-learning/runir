// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_STORAGE_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_STORAGE_HPP_

#include "runir/kr/description_logic/semantics/denotation_caches.hpp"
#include "runir/kr/features/semantics/input_values.hpp"

namespace runir::kr::description_logic::semantics
{

/// Owns the memoization of an evaluation and the inputs of contexts made without bound inputs.
class EvaluationStorage
{
    DenotationCaches m_caches;
    /// The inputs of contexts made without bound inputs: bound as features read them (features::evaluate).
    runir::kr::features::InputValues m_inputs;

public:
    EvaluationStorage() = default;
    EvaluationStorage(const EvaluationStorage&) = delete;
    EvaluationStorage& operator=(const EvaluationStorage&) = delete;
    EvaluationStorage(EvaluationStorage&&) = delete;
    EvaluationStorage& operator=(EvaluationStorage&&) = delete;
    ~EvaluationStorage() = default;

    auto& caches() noexcept { return m_caches; }

    [[nodiscard]] const auto& caches() const noexcept { return m_caches; }

    runir::kr::features::InputValues& inputs() noexcept { return m_inputs; }

    void reset_dynamic() noexcept
    {
        m_inputs.clear();
        m_caches.reset_dynamic();
    }

    void reset_all() noexcept
    {
        m_inputs.clear();
        m_caches.reset_all();
    }
};

}  // namespace runir::kr::description_logic::semantics

#endif
