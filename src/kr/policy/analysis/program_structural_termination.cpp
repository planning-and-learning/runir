// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/datasets/graph_types.hpp"
#include "runir/kr/policy/analysis/structural_termination.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "structural_termination/module_detail.hpp"

#include <cstddef>
#include <optional>
#include <tuple>
#include <type_traits>
#include <urd/repr/graphs/adjacency_lists.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>
#include <vefr/algorithms.hpp>

namespace runir::kr::policy
{

namespace detail
{
namespace
{

void analyze_modules(ProgramView program,
                     ProgramStructuralTerminationResult& result,
                     std::size_t max_features,
                     bool use_incomplete_preprocessing,
                     bool use_memory_scc_scope)
{
    for (auto module_ : program.modules())
    {
        auto module_result = structural_termination(module_, max_features, use_incomplete_preprocessing, use_memory_scc_scope);
        if (!module_result.is_terminating())
            result.status = StructuralTerminationStatus::NON_TERMINATING;
        result.module_results.push_back(std::move(module_result));
    }
}

struct ModuleCallGraph
{
    /// Modules, and an edge labelled by each call rule from the caller to the callee, numbered as found.
    urd::Store<urd::graph<VertexIndex, RuleVariantView>, urd::monotone> graph;
    urd::Store<urd::sequence<RuleVariantView>> unresolved_rules;
};

std::optional<std::size_t> find_module(ProgramView program, ModuleSymbolView symbol)
{
    const auto modules = program.modules();
    for (std::size_t position = 0; position < modules.size(); ++position)
        if (modules[static_cast<std::ptrdiff_t>(position)].symbol() == symbol)
            return position;
    return std::nullopt;
}

ModuleCallGraph build_module_call_graph(ProgramView program)
{
    const auto modules = program.modules();
    auto graph = decltype(ModuleCallGraph::graph)(urd::graph_data<std::tuple<VertexIndex, VertexIndex, RuleVariantView>> { modules.size(), {}, {} });

    auto unresolved_rules = urd::Store<urd::sequence<RuleVariantView>> {};
    for (std::size_t source_module = 0; source_module < modules.size(); ++source_module)
    {
        for (auto transition : modules[static_cast<std::ptrdiff_t>(source_module)].memory_transitions())
        {
            for (auto rule_variant : transition)
            {
                std::visit(
                    [&]<typename RuleViewT>(RuleViewT rule)
                    {
                        if constexpr (std::same_as<RuleViewT, urd::index_view<Rule<CallTag>, Repository>>)
                        {
                            const auto target_module = find_module(program, rule.callee());
                            if (!target_module)
                            {
                                unresolved_rules.push_back(rule_variant);
                                return;
                            }
                            graph.add_edge(static_cast<VertexIndex>(source_module), static_cast<VertexIndex>(*target_module), rule_variant);
                        }
                    },
                    rule_variant.variant());
            }
        }
    }

    return { std::move(graph), std::move(unresolved_rules) };
}

}  // namespace

urd::Store<urd::sequence<RuleVariantView>> find_recursive_call_rules(ProgramView program)
{
    const auto call_graph = build_module_call_graph(program);
    auto result = call_graph.unresolved_rules;
    const auto components = vefr::strong_components(call_graph.graph);
    const auto& graph = call_graph.graph;
    for (const auto edge : graph.edges())
        if (components.component[graph.source(edge)] == components.component[graph.target(edge)])
            result.push_back(graph[edge]);
    return result;
}

}  // namespace detail

ProgramStructuralTerminationResult
structural_termination(ProgramView program, std::size_t max_features, bool use_incomplete_preprocessing, bool use_memory_scc_scope)
{
    auto result = ProgramStructuralTerminationResult {};
    detail::analyze_modules(program, result, max_features, use_incomplete_preprocessing, use_memory_scc_scope);
    result.recursive_call_rules = detail::find_recursive_call_rules(program);
    if (!result.recursive_call_rules.empty())
        result.status = StructuralTerminationStatus::NON_TERMINATING;
    return result;
}

}  // namespace runir::kr::policy
