// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_EQUIVALENCE_POLICIES_GI_HPP_
#define RUNIR_DATASETS_EQUIVALENCE_POLICIES_GI_HPP_

#include "runir/datasets/equivalence_policy.hpp"
#include "runir/datasets/object_graph.hpp"

#include <concepts>
#include <mutex>
#include <urd/repr/maps/unordered_flat_map.hpp>
#include <vefr/nauty.hpp>

namespace runir::datasets
{

struct GIEquivalenceTag
{
};

template<>
struct EquivalencePolicy<GIEquivalenceTag>
{
private:
    ColorRepository& m_colors;
    urd::Store<urd::map<vefr::CanonicalForm, StateGraphVertexRef>> m_certificate_to_representative;
    std::mutex m_mutex;

public:
    explicit EquivalencePolicy(ColorRepository& colors) : m_colors(colors) {}

    template<tyr::TaskKind Kind, std::invocable Allocate>
    StateGraphVertexRef get_or_create_representative(const StateGraphVertexCandidate<Kind>& candidate, Allocate allocate)
    {
        auto object_graph = create_object_graph(candidate.state, m_colors);
        auto certificate = vefr::canonical_form(*object_graph, [&](VertexIndex v) { return object_graph->vertex_value(v).index(); });

        const auto lock = std::lock_guard(m_mutex);
        if (const auto it = m_certificate_to_representative.find(certificate); it != m_certificate_to_representative.end())
            return it->second;

        const auto representative = allocate();
        m_certificate_to_representative.emplace(std::move(certificate), representative);
        return representative;
    }
};

}  // namespace runir::datasets

#endif
