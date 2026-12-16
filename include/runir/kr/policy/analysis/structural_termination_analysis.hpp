// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_ANALYSIS_STRUCTURAL_TERMINATION_ANALYSIS_HPP_
#define RUNIR_KR_POLICY_ANALYSIS_STRUCTURAL_TERMINATION_ANALYSIS_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <urd/bits.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::policy
{

static constexpr std::size_t default_max_features = 10;
static constexpr std::size_t max_supported_features = 64;
static constexpr bool default_use_incomplete_preprocessing = true;
static constexpr bool default_use_memory_scc_scope = true;

inline void validate_feature_capacity(std::size_t num_booleans, std::size_t num_numericals)
{
    if (num_booleans > max_supported_features || num_numericals > max_supported_features - num_booleans)
        throw std::invalid_argument("structural_termination: a policy supports at most 64 Boolean and numerical features in total");
}

/// Qualitative conditions and effects in the policy's per-kind feature order.
/// Each feature belongs to exactly one of its four effect masks.
struct RuleProfile
{
    std::size_t source_memory_position = 0;
    std::size_t target_memory_position = 0;
    std::uint64_t boolean_positive_conditions = 0;
    std::uint64_t boolean_negative_conditions = 0;
    std::uint64_t numerical_greater_conditions = 0;
    std::uint64_t numerical_zero_conditions = 0;
    std::uint64_t boolean_positive_effects = 0;
    std::uint64_t boolean_negative_effects = 0;
    std::uint64_t boolean_unchanged_effects = 0;
    std::uint64_t boolean_unconstrained_effects = 0;
    std::uint64_t numerical_increase_effects = 0;
    std::uint64_t numerical_decrease_effects = 0;
    std::uint64_t numerical_unchanged_effects = 0;
    std::uint64_t numerical_unconstrained_effects = 0;

    RuleProfile(std::size_t num_booleans, std::size_t num_numericals, std::size_t source_memory_position_ = 0, std::size_t target_memory_position_ = 0) :
        source_memory_position(source_memory_position_),
        target_memory_position(target_memory_position_)
    {
        validate_feature_capacity(num_booleans, num_numericals);
        urd::bitset_span<std::uint64_t>(&boolean_unconstrained_effects, num_booleans).set();
        urd::bitset_span<std::uint64_t>(&numerical_unconstrained_effects, num_numericals).set();
    }

    template<typename ObservationTag>
    auto& conditions() noexcept
    {
        if constexpr (std::same_as<ObservationTag, Positive>)
            return boolean_positive_conditions;
        else if constexpr (std::same_as<ObservationTag, Negative>)
            return boolean_negative_conditions;
        else if constexpr (std::same_as<ObservationTag, GreaterZero>)
            return numerical_greater_conditions;
        else if constexpr (std::same_as<ObservationTag, EqualZero>)
            return numerical_zero_conditions;
        else
            static_assert(false, "unhandled condition observation tag");
    }

    template<typename FeatureTag, typename ObservationTag>
    auto& effects() noexcept
    {
        if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::BooleanTag> && std::same_as<ObservationTag, Positive>)
            return boolean_positive_effects;
        else if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::BooleanTag> && std::same_as<ObservationTag, Negative>)
            return boolean_negative_effects;
        else if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::BooleanTag> && std::same_as<ObservationTag, Unchanged>)
            return boolean_unchanged_effects;
        else if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::BooleanTag> && std::same_as<ObservationTag, Unconstrained>)
            return boolean_unconstrained_effects;
        else if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::NumericalTag> && std::same_as<ObservationTag, Increases>)
            return numerical_increase_effects;
        else if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::NumericalTag> && std::same_as<ObservationTag, Decreases>)
            return numerical_decrease_effects;
        else if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::NumericalTag> && std::same_as<ObservationTag, Unchanged>)
            return numerical_unchanged_effects;
        else if constexpr (std::same_as<FeatureTag, runir::kr::description_logic::NumericalTag> && std::same_as<ObservationTag, Unconstrained>)
            return numerical_unconstrained_effects;
        else
            static_assert(false, "unhandled effect feature or observation tag");
    }
};

struct QualitativePolicy
{
    std::size_t num_memory_states;
    std::size_t num_booleans;
    std::size_t num_numericals;
    urd::Store<urd::sequence<RuleProfile>> rule_profiles;

    QualitativePolicy(std::size_t num_memory_states_, std::size_t num_booleans_, std::size_t num_numericals_) :
        num_memory_states(num_memory_states_),
        num_booleans(num_booleans_),
        num_numericals(num_numericals_)
    {
        if (num_memory_states == 0)
            throw std::invalid_argument("a qualitative policy requires at least one memory state");
        validate_feature_capacity();
    }

    void validate_feature_capacity() const { runir::kr::policy::validate_feature_capacity(num_booleans, num_numericals); }

    [[nodiscard]] std::size_t num_valuations() const
    {
        constexpr auto digits = std::numeric_limits<std::size_t>::digits;
        if (num_booleans >= digits || num_numericals >= digits - num_booleans)
            throw std::invalid_argument("a qualitative policy has too many features to enumerate valuations");
        return std::size_t { 1 } << (num_booleans + num_numericals);
    }

    [[nodiscard]] std::size_t num_vertices() const
    {
        const auto valuations = num_valuations();
        if (num_memory_states > std::numeric_limits<std::size_t>::max() / valuations)
            throw std::invalid_argument("a qualitative policy has too many vertices");
        return valuations * num_memory_states;
    }
};

struct IncompletePolicyResult
{
    enum class FeatureKind : std::uint8_t
    {
        BOOLEAN,
        NUMERICAL
    };

    struct MarkedFeature
    {
        FeatureKind feature_kind = FeatureKind::BOOLEAN;
        std::size_t feature_position = 0;
        /// Original policy-rule positions that established this mark.
        urd::Store<urd::sequence<std::size_t>> witnessing_rule_positions;
    };

    struct ResidualMemoryScope
    {
        /// Original memory positions in this final residual SCC.
        urd::Store<urd::sequence<std::size_t>> memory_positions;
        /// Effective marks, including marks inherited through SCC refinement.
        urd::Store<urd::sequence<MarkedFeature>> marked_features;
    };

    struct BlockingReason
    {
        FeatureKind feature_kind = FeatureKind::BOOLEAN;
        std::size_t feature_position = 0;
        urd::Store<urd::sequence<std::size_t>> opposing_rule_positions;
    };

    struct SurvivingRule
    {
        std::size_t rule_position = 0;
        urd::Store<urd::sequence<BlockingReason>> blocking_reasons;
    };

    urd::Store<urd::sequence<ResidualMemoryScope>> residual_scopes;
    urd::Store<urd::sequence<SurvivingRule>> surviving_rules;

    [[nodiscard]] bool is_terminating() const noexcept { return surviving_rules.empty(); }

    /// Original rule positions not ruled out by incomplete elimination.
    [[nodiscard]] urd::Store<urd::sequence<std::size_t>> cyclic_rule_positions() const;
};

/// NON_TERMINATING: a module's qualitative policy has a cycle no feature bounds. UNKNOWN: the modules terminate, but the
/// incomplete recursion check bounds not every recursion (a program's `recursive_call_rules`).
enum class StructuralTerminationStatus : std::uint8_t
{
    TERMINATING,
    NON_TERMINATING,
    UNKNOWN,
};

struct CounterexampleVertex
{
    /// Original memory position.
    std::size_t memory_position;
    /// Full-policy axes; only the component's listed feature positions are meaningful.
    std::uint64_t boolean_values;
    std::uint64_t numerical_values;
};

struct CounterexampleEdge
{
    std::size_t source_vertex_position;
    std::size_t target_vertex_position;
    std::size_t rule_position;
};

struct CounterexampleComponent
{
    /// Original positions participating in this final cyclic SCC.
    urd::Store<urd::sequence<std::size_t>> memory_positions;
    urd::Store<urd::sequence<std::size_t>> boolean_positions;
    urd::Store<urd::sequence<std::size_t>> numerical_positions;
    urd::Store<urd::sequence<CounterexampleVertex>> vertices;
    urd::Store<urd::sequence<CounterexampleEdge>> edges;

    /// One closed path of positions into edges, preserving the rule labels.
    [[nodiscard]] urd::Store<urd::sequence<std::size_t>> cycle() const;
};

struct StructuralTerminationResult
{
    StructuralTerminationStatus status = StructuralTerminationStatus::TERMINATING;
    /// Present only on failure when incomplete preprocessing was enabled.
    std::optional<IncompletePolicyResult> incomplete_frontier;
    /// One normalized component per final cyclic SCC; empty iff terminating.
    urd::Store<urd::sequence<CounterexampleComponent>> counterexample_components;

    [[nodiscard]] bool is_terminating() const noexcept { return status == StructuralTerminationStatus::TERMINATING; }

    /// Sorted unique original rule positions on any final residual cycle.
    /// Hybrid results use the final SIEVE frontier, not the incomplete prefix.
    [[nodiscard]] urd::Store<urd::sequence<std::size_t>> cyclic_rule_positions() const;
};

/// Sound incomplete elimination; surviving rules are potentially cyclic.
IncompletePolicyResult incomplete_structural_termination(const QualitativePolicy& policy, bool use_memory_scc_scope = default_use_memory_scc_scope);

/// Decides structural termination using incomplete elimination followed by
/// complete SIEVE. A non-terminating result contains only the stable failure
/// frontier, not the algorithm's recursive trace. Policies support at most
/// 64 features in total; max_features and enumeration limits apply per
/// projected residual component.
StructuralTerminationResult structural_termination(const QualitativePolicy& policy,
                                                   std::size_t max_features = default_max_features,
                                                   bool use_incomplete_preprocessing = default_use_incomplete_preprocessing,
                                                   bool use_memory_scc_scope = default_use_memory_scc_scope);

/// The features of one final cyclic SCC of a module's policy graph.
struct SccStructuralTerminationResult
{
    urd::Store<urd::sequence<BooleanFeatureView>> booleans;
    urd::Store<urd::sequence<NumericalFeatureView>> numericals;
};

}  // namespace runir::kr::policy

#endif
