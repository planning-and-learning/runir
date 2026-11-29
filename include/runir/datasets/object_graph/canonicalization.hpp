// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_OBJECT_GRAPH_CANONICALIZATION_HPP_
#define RUNIR_DATASETS_OBJECT_GRAPH_CANONICALIZATION_HPP_

#include "runir/datasets/object_graph/color_data.hpp"

#include <yggdrasil/semantics/canonicalization.hpp>

namespace runir::datasets
{

inline bool is_canonical(const urd::data<Color>& data) noexcept { return ygg::is_canonical(data.values); }

inline void canonicalize(urd::data<Color>& data) { ygg::canonicalize(data.values); }
}  // namespace runir::datasets

#endif
