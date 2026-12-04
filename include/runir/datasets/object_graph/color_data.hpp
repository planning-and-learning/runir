// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_OBJECT_GRAPH_COLOR_DATA_HPP_
#define RUNIR_DATASETS_OBJECT_GRAPH_COLOR_DATA_HPP_

#include "runir/datasets/object_graph/declarations.hpp"

#include <urd/elements/concepts.hpp>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<>
struct data<runir::datasets::Color>
{
    urd::key<runir::datasets::Color> index;
    urd::flat_vector<runir::datasets::ColorVariant> values;

    data() = default;

    explicit data(urd::flat_vector<runir::datasets::ColorVariant> values_) : index(), values(std::move(values_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"values", &data::values>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::values> {}; }

    static constexpr auto cista_members() noexcept { return urd::Members<&data::index, &data::values> {}; }

    [[nodiscard]] urd::key<runir::datasets::Color> key() const noexcept { return urd::key<runir::datasets::Color>(index); }
};

}  // namespace urd

#endif
