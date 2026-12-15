// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SYNTAX_CNF_GRAMMAR_GENERATE_HPP_
#define RUNIR_KR_DL_SYNTAX_CNF_GRAMMAR_GENERATE_HPP_

#include "runir/kr/dl/syntax/cnf_grammar/declarations.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/syntax/repository.hpp"
#include "runir/kr/dl/semantics/constructor_view.hpp"
#include "runir/kr/dl/semantics/declarations.hpp"

#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <tyr/planning/declarations.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::dl::cnf_grammar
{

struct GenerateStatistics
{
    size_t num_generated = 0;
    size_t num_pruned = 0;
    size_t num_kept = 0;
    std::chrono::steady_clock::duration total_time = std::chrono::steady_clock::duration::zero();

    GenerateStatistics& operator+=(const GenerateStatistics& other) noexcept
    {
        num_generated += other.num_generated;
        num_pruned += other.num_pruned;
        num_kept += other.num_kept;
        total_time += other.total_time;
        return *this;
    }
};

struct GenerateOptions
{
    size_t max_syntactic_complexity = 0;
    std::optional<std::chrono::steady_clock::duration> max_time = std::nullopt;
};

enum class GenerateStatus : std::uint8_t
{
    COMPLETED,
    OUT_OF_TIME
};

struct GenerateResultsFor
{
    GenerateStatistics statistics;
    GenerateStatus status = GenerateStatus::COMPLETED;
    urd::Store<urd::sequence<runir::kr::dl::ConstructorView<runir::kr::dl::ConceptTag>>> concepts;
    urd::Store<urd::sequence<runir::kr::dl::ConstructorView<runir::kr::dl::RoleTag>>> roles;
    urd::Store<urd::sequence<runir::kr::dl::ConstructorView<runir::kr::dl::BooleanTag>>> booleans;
    urd::Store<urd::sequence<runir::kr::dl::ConstructorView<runir::kr::dl::NumericalTag>>> numericals;

    template<runir::kr::dl::CategoryTag Category>
    auto& constructors() noexcept
    {
        if constexpr (std::same_as<Category, runir::kr::dl::ConceptTag>)
            return concepts;
        else if constexpr (std::same_as<Category, runir::kr::dl::RoleTag>)
            return roles;
        else if constexpr (std::same_as<Category, runir::kr::dl::BooleanTag>)
            return booleans;
        else if constexpr (std::same_as<Category, runir::kr::dl::NumericalTag>)
            return numericals;
        else
        {
            static_assert(false, "unhandled DL category in constructors");
        }
    }
};

template<tyr::TaskKind Kind>
GenerateResultsFor generate(GrammarView grammar,
                            const urd::Store<urd::sequence<tyr::planning::StateView<Kind>>>& states,
                            runir::kr::dl::ConstructorRepository& output_repository,
                            runir::kr::dl::semantics::DenotationRepository& denotation_repository,
                            const GenerateOptions& options);
}

#endif
