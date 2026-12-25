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
    auto values() const noexcept { return member<&record_of<V>::values>(*this); }
};
}  // namespace urd

#endif
