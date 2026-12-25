// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_OBJECT_GRAPH_PREDICATE_COLOR_VIEW_HPP_
#define RUNIR_DATASETS_OBJECT_GRAPH_PREDICATE_COLOR_VIEW_HPP_

#include "runir/datasets/object_graph/predicate_color_data.hpp"

#include <fmt/base.h>
#include <tyr/formalism/predicate_view.hpp>
#include <urd/elements/view.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{
template<::tyr::formalism::FactKind T, typename V>
struct view_mixin<runir::datasets::PredicateColor<T>, V>
{
    auto predicate() const noexcept { return member<&record_of<V>::predicate>(*this); }

    auto argument_position() const noexcept { return member<&record_of<V>::argument_position>(*this); }

    auto predicate_context() const noexcept { return member<&record_of<V>::predicate_context>(*this); }
};
}  // namespace urd

// Defined in src/datasets/formatter.cpp.

/// A predicate color: context:predicate[argument position].
template<::tyr::formalism::FactKind T>
struct fmt::formatter<urd::index_view<runir::datasets::PredicateColor<T>, runir::datasets::ColorRepository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::datasets::PredicateColor<T>, runir::datasets::ColorRepository>& value,
                                         fmt::format_context& context) const;
};

#endif
