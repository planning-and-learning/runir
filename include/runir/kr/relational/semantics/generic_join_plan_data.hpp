// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_SEMANTICS_GENERIC_JOIN_PLAN_DATA_HPP_
#define RUNIR_KR_RELATIONAL_SEMANTICS_GENERIC_JOIN_PLAN_DATA_HPP_

#include "runir/kr/relational/declarations.hpp"
#include "tyr/formalism/relational/plan_data.hpp"

#include <cstddef>
#include <span>
#include <urd/elements/data.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>

/// Prepared full natural join. Variable order controls execution; output order
/// independently preserves the caller's schema. Projection is a separate operator.
template<>
struct urd::data<runir::kr::relational::GenericJoinPlan>
{
    /// The columns of each input.
    urd::Sequence<urd::Sequence<ygg::ColumnLayout, urd::flat>, urd::flat> input_columns;
    urd::Sequence<ygg::ColumnLayout, urd::flat> output_columns;
    urd::Sequence<urd::index<ygg::Column>, urd::flat> variable_order;
    /// Of each input, the positions of its columns in variable order.
    urd::Sequence<urd::Sequence<runir::kr::relational::ColumnSlice, urd::flat>, urd::flat> input_keys;
    /// Of each variable (by its depth), the inputs that have its column.
    urd::Sequence<urd::Sequence<size_t, urd::flat>, urd::flat> variable_inputs;
    /// Of each variable (by its depth), its column's position in the output.
    urd::Sequence<runir::kr::relational::ColumnSlice, urd::flat> output_positions;

    data() = default;

    data(urd::Sequence<urd::Sequence<ygg::ColumnLayout, urd::flat>, urd::flat> input_columns_,
         urd::Sequence<ygg::ColumnLayout, urd::flat> output_columns_,
         urd::Sequence<urd::index<ygg::Column>, urd::flat> variable_order_,
         urd::Sequence<urd::Sequence<runir::kr::relational::ColumnSlice, urd::flat>, urd::flat> input_keys_,
         urd::Sequence<urd::Sequence<size_t, urd::flat>, urd::flat> variable_inputs_,
         urd::Sequence<runir::kr::relational::ColumnSlice, urd::flat> output_positions_) :
        input_columns(std::move(input_columns_)),
        output_columns(std::move(output_columns_)),
        variable_order(std::move(variable_order_)),
        input_keys(std::move(input_keys_)),
        variable_inputs(std::move(variable_inputs_)),
        output_positions(std::move(output_positions_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    using fields = urd::Fields<urd::field<"input_columns", &data::input_columns>,
                               urd::field<"output_columns", &data::output_columns>,
                               urd::field<"variable_order", &data::variable_order>,
                               urd::field<"input_keys", &data::input_keys>,
                               urd::field<"variable_inputs", &data::variable_inputs>,
                               urd::field<"output_positions", &data::output_positions>>;
};

#endif
