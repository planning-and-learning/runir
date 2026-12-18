// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/policy/analysis/structural_termination/detail.hpp"
#include "kr/policy/analysis/structural_termination/scc_refinement_forest.hpp"

#include <array>
#include <cstdint>
#include <gtest/gtest.h>
#include <tuple>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::tests
{
namespace
{
kr::policy::detail::RuleProfile explicit_effects(kr::policy::detail::RuleProfile profile)
{
    profile.boolean_unconstrained_effects &= ~(profile.boolean_positive_effects | profile.boolean_negative_effects | profile.boolean_unchanged_effects);
    profile.numerical_unconstrained_effects &= ~(profile.numerical_increase_effects | profile.numerical_decrease_effects | profile.numerical_unchanged_effects);
    return profile;
}

// Previous per-feature assignment enumeration, retained as an ordered oracle.
urd::Store<urd::sequence<kr::policy::detail::PolicyEdge>> reference_policy_edges(const kr::policy::detail::QualitativePolicy& policy)
{
    auto edges = urd::Store<urd::sequence<kr::policy::detail::PolicyEdge>> {};
    for (std::size_t rule_position = 0; rule_position < policy.rule_profiles.size(); ++rule_position)
    {
        const auto& profile = policy.rule_profiles[rule_position];
        for (std::size_t valuation = 0; valuation < policy.num_valuations(); ++valuation)
        {
            const auto source = valuation * policy.num_memory_states + profile.source_memory_position;
            const auto booleans = kr::policy::detail::vertex_booleans(source, policy);
            const auto numericals = kr::policy::detail::vertex_numericals(source, policy);
            if ((profile.boolean_positive_conditions & ~booleans) || (profile.boolean_negative_conditions & booleans)
                || (profile.numerical_greater_conditions & ~numericals) || (profile.numerical_zero_conditions & numericals)
                || (profile.numerical_decrease_effects & ~numericals))
                continue;

            auto target_booleans = profile.boolean_positive_effects | (profile.boolean_unchanged_effects & booleans);
            auto target_numericals = profile.numerical_increase_effects | (profile.numerical_unchanged_effects & numericals);
            auto free_positions = urd::Store<urd::sequence<std::pair<bool, std::size_t>>> {};
            for (std::size_t position = 0; position < policy.num_booleans; ++position)
                if (profile.boolean_unconstrained_effects & (std::uint64_t { 1 } << position))
                    free_positions.emplace_back(true, position);
            for (std::size_t position = 0; position < policy.num_numericals; ++position)
                if ((profile.numerical_decrease_effects | profile.numerical_unconstrained_effects) & (std::uint64_t { 1 } << position))
                    free_positions.emplace_back(false, position);

            for (std::size_t assignment = 0; assignment < (std::size_t { 1 } << free_positions.size()); ++assignment)
            {
                for (std::size_t free = 0; free < free_positions.size(); ++free)
                {
                    const auto [is_boolean, position] = free_positions[free];
                    auto& target = is_boolean ? target_booleans : target_numericals;
                    target &= ~(std::uint64_t { 1 } << position);
                    target |= std::uint64_t { (assignment >> free) & 1 } << position;
                }
                const auto target_valuation = static_cast<std::size_t>(target_booleans | (target_numericals << policy.num_booleans));
                edges.push_back({ source, target_valuation * policy.num_memory_states + profile.target_memory_position, rule_position });
            }
        }
    }
    return edges;
}

void expect_ordered_edges_match_reference(const kr::policy::detail::QualitativePolicy& policy)
{
    const auto expected = reference_policy_edges(policy);
    const auto actual = kr::policy::detail::build_policy_edges(policy);
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t position = 0; position < actual.size(); ++position)
        EXPECT_EQ(std::tie(actual[position].source, actual[position].target, actual[position].rule_position, actual[position].alive),
                  std::tie(expected[position].source, expected[position].target, expected[position].rule_position, expected[position].alive));
}

bool monolithic_sieve_has_cycle(const kr::policy::detail::QualitativePolicy& policy)
{
    auto edges = kr::policy::detail::build_policy_edges(policy);
    return kr::policy::detail::sieve_policy_graph(edges, policy).has_cycle;
}

void expect_hybrid_matches_monolithic(const kr::policy::detail::QualitativePolicy& policy)
{ EXPECT_EQ(!kr::policy::detail::sieve_policy(policy, 4, true).components.empty(), monolithic_sieve_has_cycle(policy)); }

urd::Store<urd::sequence<kr::policy::detail::RuleProfile>> numerical_rule_universe()
{
    auto result = urd::Store<urd::sequence<kr::policy::detail::RuleProfile>> {};
    for (std::size_t source = 0; source < 2; ++source)
        for (std::size_t target = 0; target < 2; ++target)
            for (std::size_t condition = 0; condition < 3; ++condition)
                for (std::size_t effect = 0; effect < 4; ++effect)
                {
                    auto profile = kr::policy::detail::RuleProfile(0, 1, source, target);
                    if (condition == 1)
                        profile.numerical_greater_conditions |= 1;
                    else if (condition == 2)
                        profile.numerical_zero_conditions |= 1;
                    if (effect == 0)
                        profile.numerical_increase_effects = 1;
                    else if (effect == 1)
                        profile.numerical_decrease_effects = 1;
                    else if (effect == 2)
                        profile.numerical_unchanged_effects = 1;
                    result.push_back(explicit_effects(profile));
                }
    return result;
}

urd::Store<urd::sequence<kr::policy::detail::RuleProfile>> boolean_rule_universe()
{
    auto result = urd::Store<urd::sequence<kr::policy::detail::RuleProfile>> {};
    for (std::size_t source = 0; source < 2; ++source)
        for (std::size_t target = 0; target < 2; ++target)
            for (std::size_t condition = 0; condition < 3; ++condition)
                for (std::size_t effect = 0; effect < 4; ++effect)
                {
                    auto profile = kr::policy::detail::RuleProfile(1, 0, source, target);
                    if (condition == 1)
                        profile.boolean_positive_conditions |= 1;
                    else if (condition == 2)
                        profile.boolean_negative_conditions |= 1;
                    if (effect == 1)
                        profile.boolean_positive_effects |= 1;
                    else if (effect == 2)
                        profile.boolean_negative_effects |= 1;
                    else if (effect == 3)
                        profile.boolean_unchanged_effects |= 1;
                    result.push_back(explicit_effects(profile));
                }
    return result;
}

void expect_universe_matches_monolithic(const urd::Store<urd::sequence<kr::policy::detail::RuleProfile>>& profiles,
                                        std::size_t num_booleans,
                                        std::size_t num_numericals)
{
    expect_hybrid_matches_monolithic(kr::policy::detail::QualitativePolicy(2, num_booleans, num_numericals));
    for (std::size_t first = 0; first < profiles.size(); ++first)
    {
        SCOPED_TRACE(::testing::Message() << "first rule " << first);
        auto policy = kr::policy::detail::QualitativePolicy(2, num_booleans, num_numericals);
        policy.rule_profiles.push_back(profiles[first]);
        expect_hybrid_matches_monolithic(policy);
        for (std::size_t second = 0; second < profiles.size(); ++second)
        {
            SCOPED_TRACE(::testing::Message() << "second rule " << second);
            auto pair = kr::policy::detail::QualitativePolicy(2, num_booleans, num_numericals);
            pair.rule_profiles.push_back(profiles[first]);
            pair.rule_profiles.push_back(profiles[second]);
            expect_hybrid_matches_monolithic(pair);
        }
    }
}

}  // namespace

TEST(RunirTests, QualitativePolicyRequiresMemoryState) { EXPECT_THROW((void) kr::policy::detail::QualitativePolicy(0, 0, 0), std::invalid_argument); }

TEST(RunirTests, PackedPolicyEdgesPreserveEverySmallConditionEffectCombination)
{
    auto policy = kr::policy::detail::QualitativePolicy(2, 1, 1);
    for (const auto& boolean : boolean_rule_universe())
        for (const auto& numerical : numerical_rule_universe())
        {
            if (boolean.source_memory_position != numerical.source_memory_position || boolean.target_memory_position != numerical.target_memory_position)
                continue;
            auto profile = boolean;
            profile.numerical_greater_conditions = numerical.numerical_greater_conditions;
            profile.numerical_zero_conditions = numerical.numerical_zero_conditions;
            profile.numerical_increase_effects = numerical.numerical_increase_effects;
            profile.numerical_decrease_effects = numerical.numerical_decrease_effects;
            profile.numerical_unchanged_effects = numerical.numerical_unchanged_effects;
            profile.numerical_unconstrained_effects = numerical.numerical_unconstrained_effects;
            policy.rule_profiles.push_back(profile);
        }
    expect_ordered_edges_match_reference(policy);
}

TEST(RunirTests, PackedPolicyEdgesPreserveSparseFreeBitsAndUnchangedBits)
{
    for (std::size_t booleans = 0; booleans <= 4; ++booleans)
        for (std::size_t numericals = 0; numericals <= 4 - booleans; ++numericals)
        {
            auto policy = kr::policy::detail::QualitativePolicy(2, booleans, numericals);
            const auto boolean_mask = (std::uint64_t { 1 } << booleans) - 1;
            const auto numerical_mask = (std::uint64_t { 1 } << numericals) - 1;
            for (std::uint64_t free = 0; free < policy.num_valuations(); ++free)
            {
                auto profile = kr::policy::detail::RuleProfile(booleans, numericals, 0, 1);
                profile.boolean_unconstrained_effects = free & boolean_mask;
                profile.boolean_unchanged_effects = ~free & boolean_mask;
                profile.numerical_unconstrained_effects = free >> booleans;
                profile.numerical_unchanged_effects = ~(free >> booleans) & numerical_mask;
                policy.rule_profiles.push_back(profile);
            }
            expect_ordered_edges_match_reference(policy);
        }
}

TEST(RunirTests, PackedPolicyEdgesRejectFullWidthBeforePackingValuations)
{
    for (const auto booleans : { std::size_t { 0 }, std::size_t { 32 }, std::size_t { 64 } })
    {
        auto policy = kr::policy::detail::QualitativePolicy(1, booleans, 64 - booleans);
        policy.rule_profiles.emplace_back(booleans, 64 - booleans);
        EXPECT_THROW((void) kr::policy::detail::build_policy_edges(policy), std::invalid_argument);
    }
}

TEST(RunirTests, CommonFeaturePositionRejectsUndeclaredFeatureBeforeMaskShift)
{
    // A feature view's stand-in: feature_position compares by index().
    struct Feature
    {
        std::size_t key;

        [[nodiscard]] std::size_t index() const { return key; }
    };

    auto features = std::array<Feature, 64> {};
    for (std::size_t position = 0; position < features.size(); ++position)
        features[position].key = position;

    EXPECT_EQ(kr::policy::detail::feature_position(features, Feature { 63 }), 63);
    EXPECT_THROW((void) kr::policy::detail::feature_position(features, Feature { 64 }), std::invalid_argument);
    EXPECT_THROW((void) kr::policy::detail::feature_position(std::array<Feature, 0> {}, Feature { 0 }), std::invalid_argument);
}

TEST(RunirTests, CommonSieveEliminatesUnopposedDecrease)
{
    auto policy = kr::policy::detail::QualitativePolicy(1, 0, 1);
    auto profile = kr::policy::detail::RuleProfile(0, 1);
    profile.numerical_decrease_effects |= 1;
    policy.rule_profiles.push_back(explicit_effects(profile));

    auto edges = kr::policy::detail::build_policy_edges(policy);
    const auto result = kr::policy::detail::sieve_policy_graph(edges, policy);

    EXPECT_FALSE(result.has_cycle);
    EXPECT_EQ(result.component_of.size(), policy.num_vertices());
}

TEST(RunirTests, CommonSieveEliminatesUnopposedIncrease)
{
    auto policy = kr::policy::detail::QualitativePolicy(1, 0, 1);
    auto profile = kr::policy::detail::RuleProfile(0, 1);
    profile.numerical_increase_effects |= 1;
    policy.rule_profiles.push_back(explicit_effects(profile));

    auto edges = kr::policy::detail::build_policy_edges(policy);
    const auto result = kr::policy::detail::sieve_policy_graph(edges, policy);

    EXPECT_FALSE(result.has_cycle);
    EXPECT_TRUE(kr::policy::detail::incomplete_structural_termination(policy).is_terminating());
}

TEST(RunirTests, CommonSieveRetainsOpposingIncreaseDecreaseCycle)
{
    auto policy = kr::policy::detail::QualitativePolicy(1, 0, 1);
    auto increase = kr::policy::detail::RuleProfile(0, 1);
    increase.numerical_increase_effects |= 1;
    policy.rule_profiles.push_back(explicit_effects(increase));
    auto decrease = kr::policy::detail::RuleProfile(0, 1);
    decrease.numerical_decrease_effects |= 1;
    policy.rule_profiles.push_back(explicit_effects(decrease));

    auto edges = kr::policy::detail::build_policy_edges(policy);
    const auto result = kr::policy::detail::sieve_policy_graph(edges, policy);

    EXPECT_TRUE(result.has_cycle);
}

TEST(RunirTests, CommonSieveTreatsUnconstrainedNumericalEffectAsBothDirections)
{
    for (const auto progress : { &kr::policy::detail::RuleProfile::numerical_decrease_effects, &kr::policy::detail::RuleProfile::numerical_increase_effects })
    {
        auto policy = kr::policy::detail::QualitativePolicy(1, 0, 1);
        auto profile = kr::policy::detail::RuleProfile(0, 1);
        profile.*progress = 1;
        policy.rule_profiles.push_back(explicit_effects(profile));
        policy.rule_profiles.emplace_back(0, 1);

        auto edges = kr::policy::detail::build_policy_edges(policy);
        EXPECT_TRUE(kr::policy::detail::sieve_policy_graph(edges, policy).has_cycle);
        EXPECT_FALSE(kr::policy::detail::incomplete_structural_termination(policy).is_terminating());
    }
}

TEST(RunirTests, CommonSieveHandlesAcyclicMemoryTransition)
{
    auto policy = kr::policy::detail::QualitativePolicy(2, 0, 0);
    policy.rule_profiles.emplace_back(0, 0, 0, 1);

    auto edges = kr::policy::detail::build_policy_edges(policy);
    const auto result = kr::policy::detail::sieve_policy_graph(edges, policy);

    ASSERT_EQ(edges.size(), 1);
    EXPECT_EQ(edges.front().source, 0);
    EXPECT_EQ(edges.front().target, 1);
    EXPECT_FALSE(result.has_cycle);
}

TEST(RunirTests, CommonSieveStartsWithIncompleteRuleElimination)
{
    auto policy = kr::policy::detail::QualitativePolicy(1, 0, 2);
    auto decrease_y = kr::policy::detail::RuleProfile(0, 2);
    decrease_y.numerical_decrease_effects = 1;
    decrease_y.numerical_unchanged_effects = 2;
    policy.rule_profiles.push_back(explicit_effects(decrease_y));
    auto preserve_n = kr::policy::detail::RuleProfile(0, 2);
    preserve_n.numerical_unchanged_effects = 3;
    policy.rule_profiles.push_back(explicit_effects(preserve_n));

    const auto result = kr::policy::detail::sieve_policy(policy, 16, true);

    ASSERT_TRUE(monolithic_sieve_has_cycle(policy));
    ASSERT_EQ(result.components.size(), 1);
    EXPECT_EQ(result.components.front().projected.rule_positions, urd::Store<urd::sequence<std::size_t>>({ 1 }));

    const auto without_preprocessing = kr::policy::detail::sieve_policy(policy, 16, false);
    ASSERT_EQ(without_preprocessing.components.size(), 1);
    EXPECT_EQ(without_preprocessing.components.front().projected.rule_positions, urd::Store<urd::sequence<std::size_t>>({ 0, 1 }));
    const auto& edges = without_preprocessing.components.front().edges;
    ASSERT_EQ(edges.size(), 2);
    for (std::size_t position = 0; position < edges.size(); ++position)
    {
        EXPECT_EQ(std::tie(edges[position].source, edges[position].target, edges[position].rule_position), std::tuple(position, position, 1));
        EXPECT_TRUE(edges[position].alive);
    }
}

TEST(RunirTests, CommonSieveSkipsFeatureLimitWhenIncompleteProcedureTerminates)
{
    auto policy = kr::policy::detail::QualitativePolicy(1, 0, 17);
    auto decrease = kr::policy::detail::RuleProfile(0, 17);
    decrease.numerical_unchanged_effects = (std::uint64_t { 1 } << 16) - 1;
    decrease.numerical_decrease_effects = std::uint64_t { 1 } << 16;
    decrease.numerical_greater_conditions = (std::uint64_t { 1 } << 17) - 1;
    policy.rule_profiles.push_back(explicit_effects(decrease));

    const auto result = kr::policy::detail::sieve_policy(policy, 16, true);
    EXPECT_TRUE(result.components.empty());
    EXPECT_FALSE(result.scc_feature_positions.has_value());
    EXPECT_THROW((void) kr::policy::detail::sieve_policy(policy, 16, false), std::invalid_argument);
}

TEST(RunirTests, CommonSieveSplitsResidualMemoryGraph)
{
    auto policy = kr::policy::detail::QualitativePolicy(2, 0, 1);
    auto decreasing_connector = kr::policy::detail::RuleProfile(0, 1, 0, 1);
    decreasing_connector.numerical_decrease_effects = 1;
    policy.rule_profiles.push_back(explicit_effects(decreasing_connector));
    auto return_connector = kr::policy::detail::RuleProfile(0, 1, 1, 0);
    return_connector.numerical_unchanged_effects = 1;
    policy.rule_profiles.push_back(explicit_effects(return_connector));
    auto first_loop = kr::policy::detail::RuleProfile(0, 1, 0, 0);
    first_loop.numerical_unchanged_effects = 1;
    policy.rule_profiles.push_back(explicit_effects(first_loop));
    auto second_loop = kr::policy::detail::RuleProfile(0, 1, 1, 1);
    second_loop.numerical_unchanged_effects = 1;
    policy.rule_profiles.push_back(explicit_effects(second_loop));

    const auto result = kr::policy::detail::sieve_policy(policy, 16, true);

    ASSERT_TRUE(monolithic_sieve_has_cycle(policy));
    ASSERT_EQ(result.components.size(), 2);
    EXPECT_EQ(result.components[0].projected.memory_positions, urd::Store<urd::sequence<std::size_t>>({ 0 }));
    EXPECT_EQ(result.components[0].projected.rule_positions, urd::Store<urd::sequence<std::size_t>>({ 2 }));
    EXPECT_EQ(result.components[1].projected.memory_positions, urd::Store<urd::sequence<std::size_t>>({ 1 }));
    EXPECT_EQ(result.components[1].projected.rule_positions, urd::Store<urd::sequence<std::size_t>>({ 3 }));
}

TEST(RunirTests, CommonSieveProjectsTestedAndChangedFeatures)
{
    auto policy = kr::policy::detail::QualitativePolicy(1, 3, 3);
    auto profile = kr::policy::detail::RuleProfile(3, 3);
    profile.boolean_positive_conditions |= 1;
    profile.boolean_unchanged_effects |= 2;
    profile.boolean_positive_effects |= 4;
    profile.numerical_greater_conditions |= 1;
    profile.numerical_unchanged_effects |= 2;
    profile.numerical_increase_effects |= 4;
    policy.rule_profiles.push_back(explicit_effects(profile));

    constexpr auto rule_positions = std::array<std::size_t, 1> { 0 };
    const auto projected = kr::policy::detail::project_policy_components(policy, rule_positions);

    ASSERT_EQ(projected.size(), 1);
    EXPECT_EQ(projected.front().boolean_positions, urd::Store<urd::sequence<std::size_t>>({ 0, 2 }));
    EXPECT_EQ(projected.front().numerical_positions, urd::Store<urd::sequence<std::size_t>>({ 0, 2 }));
}

TEST(RunirTests, UnprojectVertexRestoresOriginalFeaturePositions)
{
    const auto projected = kr::policy::detail::ProjectedPolicyComponent { kr::policy::detail::QualitativePolicy(2, 2, 2), { 3, 1 }, { 4, 1 }, { 5, 2 }, {} };
    constexpr auto expected_booleans = std::array<std::uint64_t, 4> { 0, 16, 2, 18 };
    constexpr auto expected_numericals = std::array<std::uint64_t, 4> { 0, 32, 4, 36 };
    for (const auto memory_position : { 0u, 1u })
    {
        for (std::size_t valuation = 0; valuation < 16; ++valuation)
        {
            const auto [booleans, numericals] = kr::policy::detail::unproject_vertex(valuation * 2 + memory_position, projected);
            EXPECT_EQ(booleans, expected_booleans[valuation & 3]);
            EXPECT_EQ(numericals, expected_numericals[valuation >> 2]);
        }
    }

    const auto empty = kr::policy::detail::ProjectedPolicyComponent { kr::policy::detail::QualitativePolicy(2, 0, 0), { 3, 1 }, {}, {}, {} };
    const auto [booleans, numericals] = kr::policy::detail::unproject_vertex(1, empty);
    EXPECT_EQ(booleans, 0);
    EXPECT_EQ(numericals, 0);

    const auto boolean_high = kr::policy::detail::ProjectedPolicyComponent { kr::policy::detail::QualitativePolicy(1, 1, 0), { 0 }, { 63 }, {}, {} };
    const auto numerical_high = kr::policy::detail::ProjectedPolicyComponent { kr::policy::detail::QualitativePolicy(1, 0, 1), { 0 }, {}, { 63 }, {} };
    EXPECT_EQ(kr::policy::detail::unproject_vertex(1, boolean_high), (std::pair<std::uint64_t, std::uint64_t> { std::uint64_t { 1 } << 63, 0 }));
    EXPECT_EQ(kr::policy::detail::unproject_vertex(1, numerical_high), (std::pair<std::uint64_t, std::uint64_t> { 0, std::uint64_t { 1 } << 63 }));
}

TEST(RunirTests, CommonSieveAppliesFeatureLimitPerResidualComponent)
{
    auto policy = kr::policy::detail::QualitativePolicy(2, 0, 16);
    auto first_loop = kr::policy::detail::RuleProfile(0, 16, 0, 0);
    for (std::size_t position = 0; position < 8; ++position)
    {
        first_loop.numerical_greater_conditions |= std::uint64_t { 1 } << (position);
        first_loop.numerical_unchanged_effects |= std::uint64_t { 1 } << (position);
    }
    policy.rule_profiles.push_back(explicit_effects(first_loop));
    auto second_loop = kr::policy::detail::RuleProfile(0, 16, 1, 1);
    for (std::size_t position = 8; position < 16; ++position)
    {
        second_loop.numerical_greater_conditions |= std::uint64_t { 1 } << (position);
        second_loop.numerical_unchanged_effects |= std::uint64_t { 1 } << (position);
    }
    policy.rule_profiles.push_back(explicit_effects(second_loop));

    const auto result = kr::policy::detail::sieve_policy(policy, 14, true);

    ASSERT_EQ(result.components.size(), 2);
    EXPECT_EQ(result.components[0].projected.policy.num_numericals, 8);
    EXPECT_EQ(result.components[1].projected.policy.num_numericals, 8);
    ASSERT_TRUE(result.scc_feature_positions);
    ASSERT_EQ(result.scc_feature_positions.value().size(), 2);
    EXPECT_EQ(result.scc_feature_positions.value().front().numerical_positions, urd::Store<urd::sequence<std::size_t>>({ 0, 1, 2, 3, 4, 5, 6, 7 }));
    EXPECT_EQ(result.scc_feature_positions.value().back().numerical_positions, urd::Store<urd::sequence<std::size_t>>({ 8, 9, 10, 11, 12, 13, 14, 15 }));
}

TEST(RunirTests, CommonSieveRejectsOversizedResidualComponent)
{
    auto policy = kr::policy::detail::QualitativePolicy(1, 0, 15);
    auto loop = kr::policy::detail::RuleProfile(0, 15);
    loop.numerical_greater_conditions = (std::uint64_t { 1 } << 15) - 1;
    loop.numerical_unchanged_effects = loop.numerical_greater_conditions;
    policy.rule_profiles.push_back(explicit_effects(loop));

    EXPECT_THROW((void) kr::policy::detail::sieve_policy(policy, 14, true), std::invalid_argument);
}

TEST(RunirTests, CommonHybridSieveMatchesMonolithicForBoundedRuleUniverses)
{
    expect_universe_matches_monolithic(numerical_rule_universe(), 0, 1);
    expect_universe_matches_monolithic(boolean_rule_universe(), 1, 0);
}

TEST(RunirTests, CommonIncompleteSieveUsesDisconnectedMemoryComponents)
{
    auto policy = kr::policy::detail::QualitativePolicy(2, 1, 0);
    auto to_true = kr::policy::detail::RuleProfile(1, 0, 0, 0);
    to_true.boolean_negative_conditions |= 1;
    to_true.boolean_positive_effects |= 1;
    policy.rule_profiles.push_back(explicit_effects(to_true));
    auto to_false = kr::policy::detail::RuleProfile(1, 0, 1, 1);
    to_false.boolean_positive_conditions |= 1;
    to_false.boolean_negative_effects |= 1;
    policy.rule_profiles.push_back(explicit_effects(to_false));

    const auto result = kr::policy::detail::incomplete_structural_termination(policy);

    EXPECT_TRUE(result.is_terminating());
    EXPECT_TRUE(result.surviving_rules.empty());
}

TEST(RunirTests, CommonIncompleteSieveCanUseGlobalOpponentScope)
{
    auto policy = kr::policy::detail::QualitativePolicy(2, 1, 0);
    auto to_true = kr::policy::detail::RuleProfile(1, 0, 0, 0);
    to_true.boolean_negative_conditions |= 1;
    to_true.boolean_positive_effects |= 1;
    policy.rule_profiles.push_back(explicit_effects(to_true));
    auto to_false = kr::policy::detail::RuleProfile(1, 0, 1, 1);
    to_false.boolean_positive_conditions |= 1;
    to_false.boolean_negative_effects |= 1;
    policy.rule_profiles.push_back(explicit_effects(to_false));

    const auto result = kr::policy::detail::incomplete_structural_termination(policy, false);

    EXPECT_FALSE(result.is_terminating());
    ASSERT_EQ(result.surviving_rules.size(), 2);
    EXPECT_EQ(result.surviving_rules[0].blocking_reasons[0].opposing_rule_positions, urd::Store<urd::sequence<std::size_t>>({ 1 }));
    EXPECT_EQ(result.surviving_rules[1].blocking_reasons[0].opposing_rule_positions, urd::Store<urd::sequence<std::size_t>>({ 0 }));
}

TEST(RunirTests, GlobalMemoryScopeRefinementPreservesMarks)
{
    auto policy = kr::policy::detail::QualitativePolicy(2, 1, 1);
    policy.rule_profiles.emplace_back(1, 1, 0, 1);
    auto scopes = kr::policy::detail::ResidualMemorySccs(policy, false);
    scopes.establish_r1_mark(0, 0);
    scopes.establish_r2_mark(0, 0);

    constexpr auto remaining = std::array<std::size_t, 1> { 0 };
    for (const auto rules : { std::span<const std::size_t> {}, std::span<const std::size_t>(remaining) })
    {
        EXPECT_FALSE(scopes.refine(rules));
        const auto& forest = scopes.refinement_forest();
        ASSERT_EQ(forest.roots().size(), 1);
        ASSERT_EQ(forest.nodes().size(), 1);
        EXPECT_EQ(forest.node(forest.roots().front()).memory_positions, urd::Store<urd::sequence<std::size_t>>({ 0, 1 }));
        const auto marks = scopes.marks_for(0);
        EXPECT_EQ(marks.booleans, 1);
        EXPECT_EQ(marks.numericals, 1);
        EXPECT_EQ(marks.boolean_witnessing_rule_positions[0], (urd::Store<urd::set<std::size_t>, urd::dense>({ 0 })));
        EXPECT_EQ(marks.numerical_witnessing_rule_positions[0], (urd::Store<urd::set<std::size_t>, urd::dense>({ 0 })));
    }
}

TEST(RunirTests, SccRefinementForestInheritsMarksAcrossSplits)
{
    const auto component_of = urd::Store<urd::sequence<std::size_t>> { 0, 0, 0 };
    auto forest = kr::policy::detail::SccRefinementForest(component_of, 1, 1, 1);
    const auto root = forest.roots().front();
    forest.mark_numerical(root, 0, 0);
    forest.mark_numerical(root, 0, 2);
    forest.mark_numerical(root, 0, 0);

    const auto partitions = urd::Store<urd::sequence<urd::Store<urd::sequence<std::size_t>>>> { { 0 }, { 1, 2 } };
    const auto children = forest.split(root, partitions);
    forest.mark_boolean(children[1], 0, 1);

    const auto first_marks = forest.effective_marks(children[0]);
    EXPECT_TRUE((first_marks.numericals & 1) != 0);
    EXPECT_FALSE((first_marks.booleans & 1) != 0);
    EXPECT_EQ(first_marks.numerical_witnessing_rule_positions[0], (urd::Store<urd::set<std::size_t>, urd::dense>({ 0, 2 })));

    const auto second_marks = forest.effective_marks(children[1]);
    EXPECT_TRUE((second_marks.numericals & 1) != 0);
    EXPECT_TRUE((second_marks.booleans & 1) != 0);
    EXPECT_EQ(second_marks.numerical_witnessing_rule_positions[0], (urd::Store<urd::set<std::size_t>, urd::dense>({ 0, 2 })));
    EXPECT_EQ(second_marks.boolean_witnessing_rule_positions[0], (urd::Store<urd::set<std::size_t>, urd::dense>({ 1 })));
}

TEST(RunirTests, CommonIncompleteSieveOnlyEliminatesAcyclicMemoryRuleWithSccScope)
{
    auto policy = kr::policy::detail::QualitativePolicy(2, 0, 0);
    policy.rule_profiles.emplace_back(0, 0, 0, 1);

    const auto scoped = kr::policy::detail::incomplete_structural_termination(policy);
    const auto global = kr::policy::detail::incomplete_structural_termination(policy, false);

    EXPECT_TRUE(scoped.is_terminating());
    EXPECT_TRUE(scoped.surviving_rules.empty());
    EXPECT_FALSE(global.is_terminating());
    ASSERT_EQ(global.surviving_rules.size(), 1);
    EXPECT_EQ(global.surviving_rules.front().rule_position, 0);
}

TEST(RunirTests, CommonIncompleteSieveDoesNotLeakMarksAcrossMemoryComponents)
{
    auto policy = kr::policy::detail::QualitativePolicy(2, 0, 2);

    auto mark_y = kr::policy::detail::RuleProfile(0, 2, 0, 0);
    mark_y.numerical_greater_conditions |= 1;
    mark_y.numerical_decrease_effects = 1;
    mark_y.numerical_unchanged_effects = 2;
    policy.rule_profiles.push_back(explicit_effects(mark_y));

    auto decrease_n = kr::policy::detail::RuleProfile(0, 2, 1, 1);
    decrease_n.numerical_greater_conditions |= 1;
    decrease_n.numerical_greater_conditions |= 2;
    decrease_n.numerical_decrease_effects = 2;
    decrease_n.numerical_unchanged_effects = 1;
    policy.rule_profiles.push_back(explicit_effects(decrease_n));

    auto increase_n = kr::policy::detail::RuleProfile(0, 2, 1, 1);
    increase_n.numerical_zero_conditions |= 1;
    increase_n.numerical_zero_conditions |= 2;
    increase_n.numerical_increase_effects = 2;
    policy.rule_profiles.push_back(explicit_effects(increase_n));

    const auto result = kr::policy::detail::incomplete_structural_termination(policy);

    ASSERT_FALSE(result.is_terminating());
    ASSERT_EQ(result.surviving_rules.size(), 2);
    EXPECT_EQ(result.surviving_rules[0].rule_position, 1);
    EXPECT_EQ(result.surviving_rules[1].rule_position, 2);
    ASSERT_EQ(result.surviving_rules[0].blocking_reasons.size(), 1);
    EXPECT_EQ(result.surviving_rules[0].blocking_reasons[0].opposing_rule_positions, urd::Store<urd::sequence<std::size_t>>({ 2 }));
}

TEST(RunirTests, CommonIncompleteSieveInheritsMarksWhenMemoryComponentSplits)
{
    for (const auto y_position : { 1u, 63u })
    {
        SCOPED_TRACE(y_position);
        const auto y = std::uint64_t { 1 } << y_position;
        constexpr auto n = std::uint64_t { 1 };
        auto policy = kr::policy::detail::QualitativePolicy(2, 0, y_position + 1);

        auto mark_y = kr::policy::detail::RuleProfile(0, y_position + 1, 0, 1);
        mark_y.numerical_greater_conditions = y;
        mark_y.numerical_decrease_effects = y;
        mark_y.numerical_unchanged_effects = n;
        policy.rule_profiles.push_back(explicit_effects(mark_y));

        auto return_to_m0 = kr::policy::detail::RuleProfile(0, y_position + 1, 1, 0);
        return_to_m0.numerical_unchanged_effects = y | n;
        policy.rule_profiles.push_back(explicit_effects(return_to_m0));

        auto decrease_n = kr::policy::detail::RuleProfile(0, y_position + 1, 1, 1);
        decrease_n.numerical_greater_conditions = y | n;
        decrease_n.numerical_decrease_effects = n;
        decrease_n.numerical_unchanged_effects = y;
        policy.rule_profiles.push_back(explicit_effects(decrease_n));

        auto increase_n = kr::policy::detail::RuleProfile(0, y_position + 1, 1, 1);
        increase_n.numerical_zero_conditions = y | n;
        increase_n.numerical_increase_effects = n;
        increase_n.numerical_unchanged_effects = y;
        policy.rule_profiles.push_back(explicit_effects(increase_n));

        const auto result = kr::policy::detail::incomplete_structural_termination(policy);

        EXPECT_TRUE(result.is_terminating());
        EXPECT_TRUE(result.surviving_rules.empty());
    }
}

TEST(RunirTests, CommonIncompleteSievePrefersMarkingWitnessOverR3)
{
    auto policy = kr::policy::detail::QualitativePolicy(1, 1, 3);

    auto mark_y = kr::policy::detail::RuleProfile(1, 3);
    mark_y.numerical_greater_conditions |= 1;
    mark_y.boolean_unchanged_effects |= 1;
    mark_y.numerical_decrease_effects = 1;
    mark_y.numerical_unchanged_effects = 6;
    policy.rule_profiles.push_back(explicit_effects(mark_y));

    auto mark_z = kr::policy::detail::RuleProfile(1, 3);
    mark_z.numerical_greater_conditions |= 1;
    mark_z.numerical_greater_conditions |= 2;
    mark_z.numerical_greater_conditions |= 4;
    mark_z.boolean_unchanged_effects |= 1;
    mark_z.numerical_decrease_effects = 6;
    mark_z.numerical_unchanged_effects = 1;
    policy.rule_profiles.push_back(explicit_effects(mark_z));

    auto increase_x = kr::policy::detail::RuleProfile(1, 3);
    increase_x.numerical_zero_conditions |= 1;
    increase_x.boolean_unchanged_effects |= 1;
    increase_x.numerical_increase_effects = 2;
    increase_x.numerical_unchanged_effects = 5;
    policy.rule_profiles.push_back(explicit_effects(increase_x));

    auto to_true = kr::policy::detail::RuleProfile(1, 3);
    to_true.boolean_negative_conditions |= 1;
    to_true.numerical_greater_conditions |= 4;
    to_true.boolean_positive_effects |= 1;
    to_true.numerical_unchanged_effects = 7;
    policy.rule_profiles.push_back(explicit_effects(to_true));

    auto to_false = kr::policy::detail::RuleProfile(1, 3);
    to_false.boolean_positive_conditions |= 1;
    to_false.numerical_zero_conditions |= 4;
    to_false.boolean_negative_effects |= 1;
    to_false.numerical_unchanged_effects = 7;
    policy.rule_profiles.push_back(explicit_effects(to_false));

    const auto result = kr::policy::detail::incomplete_structural_termination(policy);

    EXPECT_TRUE(result.is_terminating());
    EXPECT_TRUE(result.surviving_rules.empty());
}

TEST(RunirTests, CommonIncompleteSieveMarksParentBeforeMemorySplit)
{
    auto policy = kr::policy::detail::QualitativePolicy(2, 2, 0);
    auto connector = kr::policy::detail::RuleProfile(2, 0, 0, 1);
    connector.boolean_unchanged_effects = 3;
    policy.rule_profiles.push_back(explicit_effects(connector));

    auto mark_y = kr::policy::detail::RuleProfile(2, 0, 1, 0);
    mark_y.boolean_negative_conditions |= 1;
    mark_y.boolean_positive_effects |= 1;
    mark_y.boolean_unchanged_effects |= 2;
    policy.rule_profiles.push_back(explicit_effects(mark_y));

    auto first_to_true = kr::policy::detail::RuleProfile(2, 0, 0, 0);
    first_to_true.boolean_positive_conditions |= 1;
    first_to_true.boolean_negative_conditions |= 2;
    first_to_true.boolean_unchanged_effects |= 1;
    first_to_true.boolean_positive_effects |= 2;
    policy.rule_profiles.push_back(explicit_effects(first_to_true));

    auto first_to_false = kr::policy::detail::RuleProfile(2, 0, 0, 0);
    first_to_false.boolean_negative_conditions |= 1;
    first_to_false.boolean_positive_conditions |= 2;
    first_to_false.boolean_unchanged_effects |= 1;
    first_to_false.boolean_negative_effects |= 2;
    policy.rule_profiles.push_back(explicit_effects(first_to_false));

    auto second_to_true = kr::policy::detail::RuleProfile(2, 0, 1, 1);
    second_to_true.boolean_negative_conditions |= 1;
    second_to_true.boolean_negative_conditions |= 2;
    second_to_true.boolean_unchanged_effects |= 1;
    second_to_true.boolean_positive_effects |= 2;
    policy.rule_profiles.push_back(explicit_effects(second_to_true));

    auto second_to_false = kr::policy::detail::RuleProfile(2, 0, 1, 1);
    second_to_false.boolean_positive_conditions |= 1;
    second_to_false.boolean_positive_conditions |= 2;
    second_to_false.boolean_unchanged_effects |= 1;
    second_to_false.boolean_negative_effects |= 2;
    policy.rule_profiles.push_back(explicit_effects(second_to_false));

    const auto result = kr::policy::detail::incomplete_structural_termination(policy);

    EXPECT_TRUE(result.is_terminating());
    EXPECT_TRUE(result.surviving_rules.empty());
}

TEST(RunirTests, CommonIncompleteSieveDoesNotMarkCrossSccRule)
{
    auto policy = kr::policy::detail::QualitativePolicy(2, 2, 0);

    auto cross = kr::policy::detail::RuleProfile(2, 0, 0, 1);
    cross.boolean_negative_conditions |= 1;
    cross.boolean_positive_effects |= 1;
    cross.boolean_unchanged_effects |= 2;
    policy.rule_profiles.push_back(explicit_effects(cross));

    auto opposing_loop = kr::policy::detail::RuleProfile(2, 0, 1, 1);
    opposing_loop.boolean_positive_conditions |= 1;
    opposing_loop.boolean_negative_effects |= 1;
    opposing_loop.boolean_unchanged_effects |= 2;
    policy.rule_profiles.push_back(explicit_effects(opposing_loop));

    auto to_true = kr::policy::detail::RuleProfile(2, 0, 0, 0);
    to_true.boolean_positive_conditions |= 1;
    to_true.boolean_negative_conditions |= 2;
    to_true.boolean_unchanged_effects |= 1;
    to_true.boolean_positive_effects |= 2;
    policy.rule_profiles.push_back(explicit_effects(to_true));

    auto to_false = kr::policy::detail::RuleProfile(2, 0, 0, 0);
    to_false.boolean_negative_conditions |= 1;
    to_false.boolean_positive_conditions |= 2;
    to_false.boolean_unchanged_effects |= 1;
    to_false.boolean_negative_effects |= 2;
    policy.rule_profiles.push_back(explicit_effects(to_false));

    const auto result = kr::policy::detail::incomplete_structural_termination(policy);

    ASSERT_FALSE(result.is_terminating());
    ASSERT_EQ(result.surviving_rules.size(), 2);
    EXPECT_EQ(result.surviving_rules[0].rule_position, 2);
    EXPECT_EQ(result.surviving_rules[1].rule_position, 3);
}

TEST(RunirTests, CommonIncompleteSieveTreatsUnconstrainedBooleanEffectAsOpponent)
{
    auto policy = kr::policy::detail::QualitativePolicy(1, 1, 0);
    auto to_true = kr::policy::detail::RuleProfile(1, 0);
    to_true.boolean_negative_conditions |= 1;
    to_true.boolean_positive_effects |= 1;
    policy.rule_profiles.push_back(explicit_effects(to_true));
    policy.rule_profiles.emplace_back(1, 0);

    const auto result = kr::policy::detail::incomplete_structural_termination(policy);

    ASSERT_FALSE(result.is_terminating());
    ASSERT_EQ(result.surviving_rules.size(), 2);
    ASSERT_EQ(result.surviving_rules.front().blocking_reasons.size(), 1);
    EXPECT_EQ(result.surviving_rules.front().blocking_reasons.front().feature_kind, kr::policy::detail::IncompletePolicyResult::FeatureKind::BOOLEAN);
    EXPECT_EQ(result.surviving_rules.front().blocking_reasons.front().opposing_rule_positions, urd::Store<urd::sequence<std::size_t>>({ 1 }));
}

TEST(RunirTests, CommonIncompleteSieveHasNoFeatureLimit)
{
    for (const auto position : { 16u, 63u })
        for (const auto progress :
             { &kr::policy::detail::RuleProfile::numerical_decrease_effects, &kr::policy::detail::RuleProfile::numerical_increase_effects })
        {
            SCOPED_TRACE(position);
            auto policy = kr::policy::detail::QualitativePolicy(1, 0, position + 1);
            auto rule = kr::policy::detail::RuleProfile(0, position + 1);
            rule.*progress = std::uint64_t { 1 } << position;
            policy.rule_profiles.push_back(explicit_effects(rule));

            EXPECT_TRUE(kr::policy::detail::incomplete_structural_termination(policy).is_terminating());
        }
}

TEST(RunirTests, CommonIncompleteSievePreservesOriginalPositionsAndReasonOrder)
{
    using FeatureKind = kr::policy::detail::IncompletePolicyResult::FeatureKind;

    auto policy = kr::policy::detail::QualitativePolicy(1, 1, 2);
    auto eliminated = kr::policy::detail::RuleProfile(1, 2);
    eliminated.numerical_unchanged_effects = 1;
    eliminated.numerical_decrease_effects = 2;
    policy.rule_profiles.push_back(explicit_effects(eliminated));

    auto first_survivor = kr::policy::detail::RuleProfile(1, 2);
    first_survivor.boolean_negative_conditions |= 1;
    first_survivor.boolean_positive_effects |= 1;
    first_survivor.numerical_unchanged_effects = 2;
    first_survivor.numerical_decrease_effects = 1;
    policy.rule_profiles.push_back(explicit_effects(first_survivor));

    auto second_survivor = kr::policy::detail::RuleProfile(1, 2);
    second_survivor.boolean_positive_conditions |= 1;
    second_survivor.boolean_negative_effects |= 1;
    second_survivor.numerical_unchanged_effects = 2;
    second_survivor.numerical_increase_effects = 1;
    policy.rule_profiles.push_back(explicit_effects(second_survivor));

    const auto result = kr::policy::detail::incomplete_structural_termination(policy);

    ASSERT_EQ(result.surviving_rules.size(), 2);
    EXPECT_EQ(result.surviving_rules[0].rule_position, 1);
    EXPECT_EQ(result.surviving_rules[1].rule_position, 2);

    ASSERT_EQ(result.surviving_rules[0].blocking_reasons.size(), 2);
    EXPECT_EQ(result.surviving_rules[0].blocking_reasons[0].feature_kind, FeatureKind::NUMERICAL);
    EXPECT_EQ(result.surviving_rules[0].blocking_reasons[0].feature_position, 0);
    EXPECT_EQ(result.surviving_rules[0].blocking_reasons[0].opposing_rule_positions, urd::Store<urd::sequence<std::size_t>>({ 2 }));
    EXPECT_EQ(result.surviving_rules[0].blocking_reasons[1].feature_kind, FeatureKind::BOOLEAN);
    EXPECT_EQ(result.surviving_rules[0].blocking_reasons[1].feature_position, 0);
    EXPECT_EQ(result.surviving_rules[0].blocking_reasons[1].opposing_rule_positions, urd::Store<urd::sequence<std::size_t>>({ 2 }));

    ASSERT_EQ(result.surviving_rules[1].blocking_reasons.size(), 2);
    EXPECT_EQ(result.surviving_rules[1].blocking_reasons[0].feature_kind, FeatureKind::NUMERICAL);
    EXPECT_EQ(result.surviving_rules[1].blocking_reasons[0].feature_position, 0);
    EXPECT_EQ(result.surviving_rules[1].blocking_reasons[0].opposing_rule_positions, urd::Store<urd::sequence<std::size_t>>({ 1 }));
    EXPECT_EQ(result.surviving_rules[1].blocking_reasons[1].feature_kind, FeatureKind::BOOLEAN);
    EXPECT_EQ(result.surviving_rules[1].blocking_reasons[1].opposing_rule_positions, urd::Store<urd::sequence<std::size_t>>({ 1 }));
}

TEST(RunirTests, CommonIncompleteSieveDoesNotMarkFeatureAfterR3Elimination)
{
    auto policy = kr::policy::detail::QualitativePolicy(1, 1, 2);

    auto mark_y = kr::policy::detail::RuleProfile(1, 2);
    mark_y.numerical_greater_conditions |= 1;
    mark_y.boolean_unchanged_effects |= 1;
    mark_y.numerical_decrease_effects = 1;
    mark_y.numerical_unchanged_effects = 2;
    policy.rule_profiles.push_back(explicit_effects(mark_y));

    auto r3_eliminated = kr::policy::detail::RuleProfile(1, 2);
    r3_eliminated.numerical_greater_conditions |= 1;
    r3_eliminated.numerical_greater_conditions |= 2;
    r3_eliminated.boolean_unchanged_effects |= 1;
    r3_eliminated.numerical_decrease_effects = 2;
    r3_eliminated.numerical_unchanged_effects = 1;
    policy.rule_profiles.push_back(explicit_effects(r3_eliminated));

    auto to_true = kr::policy::detail::RuleProfile(1, 2);
    to_true.boolean_negative_conditions |= 1;
    to_true.numerical_zero_conditions |= 1;
    to_true.numerical_zero_conditions |= 2;
    to_true.boolean_positive_effects |= 1;
    to_true.numerical_increase_effects = 2;
    to_true.numerical_unchanged_effects = 1;
    policy.rule_profiles.push_back(explicit_effects(to_true));

    auto to_false = kr::policy::detail::RuleProfile(1, 2);
    to_false.boolean_positive_conditions |= 1;
    to_false.numerical_zero_conditions |= 1;
    to_false.numerical_greater_conditions |= 2;
    to_false.boolean_negative_effects |= 1;
    to_false.numerical_decrease_effects = 2;
    to_false.numerical_unchanged_effects = 1;
    policy.rule_profiles.push_back(explicit_effects(to_false));

    const auto result = kr::policy::detail::incomplete_structural_termination(policy);

    ASSERT_FALSE(result.is_terminating());
    ASSERT_EQ(result.surviving_rules.size(), 2);
    EXPECT_EQ(result.surviving_rules[0].rule_position, 2);
    EXPECT_EQ(result.surviving_rules[1].rule_position, 3);
    ASSERT_EQ(result.surviving_rules[0].blocking_reasons.size(), 2);
    EXPECT_EQ(result.surviving_rules[0].blocking_reasons[0].opposing_rule_positions, urd::Store<urd::sequence<std::size_t>>({ 3 }));
    EXPECT_EQ(result.surviving_rules[0].blocking_reasons[1].opposing_rule_positions, urd::Store<urd::sequence<std::size_t>>({ 3 }));
    ASSERT_EQ(result.surviving_rules[1].blocking_reasons.size(), 2);
    EXPECT_EQ(result.surviving_rules[1].blocking_reasons[0].opposing_rule_positions, urd::Store<urd::sequence<std::size_t>>({ 2 }));
    EXPECT_EQ(result.surviving_rules[1].blocking_reasons[1].opposing_rule_positions, urd::Store<urd::sequence<std::size_t>>({ 2 }));

    EXPECT_EQ(!kr::policy::detail::sieve_policy(policy, 16, true).components.empty(), monolithic_sieve_has_cycle(policy));
}

TEST(RunirTests, CommonSieveReportsProjectedSccBeforeCompleteFiltering)
{
    auto policy = kr::policy::detail::QualitativePolicy(1, 0, 1);
    auto decrease = kr::policy::detail::RuleProfile(0, 1);
    decrease.numerical_decrease_effects |= 1;
    policy.rule_profiles.push_back(explicit_effects(decrease));

    const auto result = kr::policy::detail::sieve_policy(policy, 16, false);

    EXPECT_TRUE(result.components.empty());
    ASSERT_TRUE(result.scc_feature_positions);
    ASSERT_EQ(result.scc_feature_positions.value().size(), 1);
    EXPECT_TRUE(result.scc_feature_positions.value().front().boolean_positions.empty());
    EXPECT_EQ(result.scc_feature_positions.value().front().numerical_positions, urd::Store<urd::sequence<std::size_t>>({ 0 }));
}

TEST(RunirTests, CommonSieveReportsEngagedEmptySccsWhenCompleteStageRuns)
{
    const auto result = kr::policy::detail::sieve_policy(kr::policy::detail::QualitativePolicy(1, 0, 0), 16, false);

    EXPECT_TRUE(result.components.empty());
    ASSERT_TRUE(result.scc_feature_positions);
    EXPECT_TRUE(result.scc_feature_positions.value().empty());
}

}  // namespace runir::tests
