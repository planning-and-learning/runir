// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_OBJECT_GRAPH_PREDICATE_COLOR_VIEW_HPP_
#define RUNIR_DATASETS_OBJECT_GRAPH_PREDICATE_COLOR_VIEW_HPP_

#include "runir/datasets/object_graph/predicate_color_data.hpp"

#include <tyr/formalism/predicate_view.hpp>
#include <urd/elements/view.hpp>

namespace urd
{
template<::tyr::formalism::FactKind T, typename V>
struct view_mixin<runir::datasets::PredicateColor<T>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto predicate() const noexcept { return self().template member<&urd::record_of<V>::predicate>(); }

    auto argument_position() const noexcept { return self().template member<&urd::record_of<V>::argument_position>(); }

    auto predicate_context() const noexcept { return self().template member<&urd::record_of<V>::predicate_context>(); }
};
}  // namespace urd

#endif
