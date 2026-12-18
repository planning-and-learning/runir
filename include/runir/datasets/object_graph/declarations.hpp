// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_OBJECT_GRAPH_DECLARATIONS_HPP_
#define RUNIR_DATASETS_OBJECT_GRAPH_DECLARATIONS_HPP_

#include <cstdint>
#include <fmt/base.h>
#include <string_view>
#include <tyr/formalism/declarations.hpp>
#include <urd/elements/index.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::datasets
{

template<::tyr::formalism::FactKind T>
struct PredicateColor
{
    static constexpr std::string_view name = urd::joined_name<"PredicateColor", T::name>;
    using storage = urd::interned;
};

struct Color
{
    using storage = urd::interned;
    static constexpr auto name = "Color";
};

enum class PredicateContext : std::uint8_t
{
    STATE,
    GOAL,
};

class ColorRepository;

/// One predicate color of a vertex color: of a static or a fluent predicate.
using ColorVariant =
    urd::index_variant<boost::mp11::mp_transform<PredicateColor, boost::mp11::mp_list<::tyr::formalism::StaticTag, ::tyr::formalism::FluentTag>>>;

}  // namespace runir::datasets

// Defined in src/datasets/formatter.cpp.

/// A predicate context: state or goal.
template<>
struct fmt::formatter<runir::datasets::PredicateContext> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::datasets::PredicateContext& value, fmt::format_context& context) const;
};

#endif
