// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_DECLARATIONS_HPP_
#define RUNIR_DATASETS_DECLARATIONS_HPP_

#include <string_view>
#include <tyr/declarations.hpp>
#include <urd/elements/index.hpp>
#include <urd/elements/concepts.hpp>

namespace runir::datasets
{

/// The labels of the state and equivalence graphs' vertices and edges (records: data<...>, the graph's elements).
template<tyr::TaskKind Kind>
struct StateGraphVertexLabel
{
    static constexpr std::string_view name = urd::joined_name<"StateGraphVertexLabel", Kind::name>;
    using storage = urd::interned;
};

template<tyr::TaskKind Kind>
struct AnnotatedStateGraphVertexLabel
{
    static constexpr std::string_view name = urd::joined_name<"AnnotatedStateGraphVertexLabel", Kind::name>;
    using storage = urd::interned;
};

struct StateGraphEdgeLabel
{
    static constexpr std::string_view name = "StateGraphEdgeLabel";
    using storage = urd::interned;
};

struct EquivalenceVertexLabel
{
    static constexpr std::string_view name = "EquivalenceVertexLabel";
    using storage = urd::interned;
};

struct AnnotatedEquivalenceVertexLabel
{
    static constexpr std::string_view name = "AnnotatedEquivalenceVertexLabel";
    using storage = urd::interned;
};

struct EquivalenceEdgeLabel
{
    static constexpr std::string_view name = "EquivalenceEdgeLabel";
    using storage = urd::interned;
};

}  // namespace runir::datasets

#endif
