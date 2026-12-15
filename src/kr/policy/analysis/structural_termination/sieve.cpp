// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "detail.hpp"
#include "runir/datasets/graph_types.hpp"

#include <algorithm>
#include <limits>
#include <urd/repr/graphs/csr_graph.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vefr/algorithms.hpp>

namespace runir::kr::policy::detail
{

namespace
{
struct ComponentProfile
{
    std::uint64_t numerical_decreased_or_unconstrained = 0;
    std::uint64_t numerical_increased_or_unconstrained = 0;
    std::uint64_t boolean_flipped_to_true = 0;
    std::uint64_t boolean_flipped_to_false = 0;
};

urd::Store<urd::sequence<ComponentProfile>>
summarize_opposing_changes(const urd::Store<urd::sequence<PolicyEdge>>& edges, const QualitativePolicy& policy, const StrongComponents& components)
{
    auto profiles = urd::Store<urd::sequence<ComponentProfile>>(components.count);
    for (const auto& edge : edges)
    {
        if (!edge.alive || components.component_of[edge.source] != components.component_of[edge.target])
            continue;

        auto& component = profiles[components.component_of[edge.source]];
        const auto& rule = policy.rule_profiles[edge.rule_position];
        component.numerical_decreased_or_unconstrained |= rule.numerical_decrease_effects | rule.numerical_unconstrained_effects;
        component.numerical_increased_or_unconstrained |= rule.numerical_increase_effects | rule.numerical_unconstrained_effects;

        const auto source_booleans = vertex_booleans(edge.source, policy);
        const auto target_booleans = vertex_booleans(edge.target, policy);
        component.boolean_flipped_to_true |= target_booleans & ~source_booleans;
        component.boolean_flipped_to_false |= source_booleans & ~target_booleans;
    }
    return profiles;
}

bool remove_unopposed_edges(urd::Store<urd::sequence<PolicyEdge>>& edges,
                            const QualitativePolicy& policy,
                            const StrongComponents& components,
                            const urd::Store<urd::sequence<ComponentProfile>>& component_profiles)
{
    auto removed = false;
    for (auto& edge : edges)
    {
        if (!edge.alive || components.component_of[edge.source] != components.component_of[edge.target])
            continue;

        const auto& component = component_profiles[components.component_of[edge.source]];
        const auto& rule = policy.rule_profiles[edge.rule_position];
        const auto source_booleans = vertex_booleans(edge.source, policy);
        const auto target_booleans = vertex_booleans(edge.target, policy);

        if ((rule.numerical_decrease_effects & ~component.numerical_increased_or_unconstrained)
            || (rule.numerical_increase_effects & ~component.numerical_decreased_or_unconstrained)
            || (source_booleans & ~target_booleans & ~component.boolean_flipped_to_true)
            || (target_booleans & ~source_booleans & ~component.boolean_flipped_to_false))
        {
            edge.alive = false;
            removed = true;
        }
    }
    return removed;
}

bool contains_cycle(const urd::Store<urd::sequence<PolicyEdge>>& edges, const StrongComponents& components)
{
    return std::any_of(edges.begin(),
                       edges.end(),
                       [&](const auto& edge) { return edge.alive && components.component_of[edge.source] == components.component_of[edge.target]; });
}

}  // namespace

StrongComponents find_strong_components(const urd::Store<urd::sequence<PolicyEdge>>& edges, std::size_t num_vertices)
{
    if (num_vertices > std::numeric_limits<VertexIndex>::max())
        throw std::invalid_argument("structural_termination: a policy graph has too many vertices");
    if (edges.size() > std::numeric_limits<EdgeIndex>::max())
        throw std::invalid_argument("structural_termination: a policy graph has too many edges");

    using Edge = std::pair<VertexIndex, VertexIndex>;
    auto alive = urd::Store<urd::sequence<Edge>> {};
    for (const auto& edge : edges)
        if (edge.alive)
            alive.emplace_back(static_cast<VertexIndex>(edge.source), static_cast<VertexIndex>(edge.target));
    const auto graph = urd::Store<urd::graph<VertexIndex>, urd::frozen>(urd::graph_data<Edge> { num_vertices, alive, {} });
    auto components = vefr::strong_components(graph);
    auto component_of = urd::Store<urd::sequence<std::size_t>>(components.component.begin(), components.component.end());
    return { components.count, std::move(component_of) };
}

SieveResult sieve_policy_graph(urd::Store<urd::sequence<PolicyEdge>>& edges, const QualitativePolicy& policy)
{
    auto components = StrongComponents {};
    auto removed_edges = true;
    while (removed_edges)
    {
        components = find_strong_components(edges, policy.num_vertices());
        const auto component_profiles = summarize_opposing_changes(edges, policy, components);
        removed_edges = remove_unopposed_edges(edges, policy, components, component_profiles);
    }
    return { contains_cycle(edges, components), std::move(components.component_of) };
}

namespace
{
PolicySieveResult
sieve_policy_for_rules(const QualitativePolicy& policy, std::size_t max_features, const urd::Store<urd::sequence<std::size_t>>& rule_positions)
{
    auto projected_components = project_policy_components(policy, rule_positions);
    auto result = PolicySieveResult { .components = {}, .scc_feature_positions = urd::Store<urd::sequence<SccFeaturePositions>> {} };
    result.scc_feature_positions->reserve(projected_components.size());
    for (const auto& projected : projected_components)
        result.scc_feature_positions->push_back(SccFeaturePositions { projected.boolean_positions, projected.numerical_positions });

    for (const auto& projected : projected_components)
    {
        if (projected.policy.num_booleans > max_features || projected.policy.num_numericals > max_features - projected.policy.num_booleans)
            throw std::invalid_argument("structural_termination: a residual memory component has too many relevant features.");
        if (projected.policy.num_vertices() > std::numeric_limits<VertexIndex>::max())
            throw std::invalid_argument("structural_termination: a residual policy graph has too many vertices");
    }

    for (auto& projected : projected_components)
    {
        auto edges = build_policy_edges(projected.policy);
        auto sieve = sieve_policy_graph(edges, projected.policy);
        if (sieve.has_cycle)
        {
            erase_if(edges, [&](const auto& edge) { return !edge.alive || sieve.component_of[edge.source] != sieve.component_of[edge.target]; });
            result.components.push_back(SievedPolicyComponent { std::move(projected), std::move(edges), std::move(sieve) });
        }
    }
    return result;
}
}  // namespace

PolicySieveResult sieve_policy(const QualitativePolicy& policy, std::size_t max_features, const IncompletePolicyResult& incomplete_result)
{
    // Rule elimination is a prefix of complete SIEVE: every removed rule has
    // no edge in a surviving configuration SCC.
    if (incomplete_result.is_terminating())
        return { .components = {}, .scc_feature_positions = std::nullopt };

    return sieve_policy_for_rules(policy, max_features, incomplete_result.cyclic_rule_positions());
}

PolicySieveResult sieve_policy(const QualitativePolicy& policy, std::size_t max_features, bool use_incomplete_preprocessing)
{
    if (use_incomplete_preprocessing)
    {
        const auto incomplete_result = detail::incomplete_structural_termination(policy);
        return sieve_policy(policy, max_features, incomplete_result);
    }

    auto rule_positions = urd::Store<urd::sequence<std::size_t>> {};
    rule_positions.reserve(policy.rule_profiles.size());
    for (std::size_t position = 0; position < policy.rule_profiles.size(); ++position)
        rule_positions.push_back(position);
    return sieve_policy_for_rules(policy, max_features, rule_positions);
}

}  // namespace runir::kr::policy::detail
