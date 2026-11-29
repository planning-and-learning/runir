// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_OBJECT_GRAPH_COLOR_VIEW_HPP_
#define RUNIR_DATASETS_OBJECT_GRAPH_COLOR_VIEW_HPP_

#include "runir/datasets/object_graph/color_data.hpp"

#include <urd/elements/view.hpp>

namespace urd
{
template<typename V>
struct view_mixin<runir::datasets::Color, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto values() const noexcept { return self().template member<&urd::record_of<V>::values>(); }
};
}  // namespace urd

#endif
