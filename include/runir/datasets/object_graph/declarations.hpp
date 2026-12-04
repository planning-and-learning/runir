// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_OBJECT_GRAPH_DECLARATIONS_HPP_
#define RUNIR_DATASETS_OBJECT_GRAPH_DECLARATIONS_HPP_

#include <cista/containers/variant.h>
#include <cstdint>
#include <string_view>
#include <tyr/formalism/declarations.hpp>
#include <urd/elements/index.hpp>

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

#endif
