// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_SEMANTICS_PLAN_CONSTRUCTION_HPP_
#define RUNIR_KR_RELATIONAL_SEMANTICS_PLAN_CONSTRUCTION_HPP_

#include "runir/kr/relational/declarations.hpp"
#include "runir/kr/relational/semantics/distance_plan_data.hpp"
#include "runir/kr/relational/semantics/generic_join_plan_data.hpp"
#include "tyr/formalism/relational/plan_construction.hpp"

#include <cstddef>
#include <span>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

/// The plans made from their inputs' columns, which they validate (make_*), and what is computed from a plan.
namespace runir::kr::relational
{
/// Joins inputs of the columns `inputs`, enumerating their variables in `variable_order`, its output in `output_order`.
urd::data<GenericJoinPlan> make_generic_join_plan(std::span<const urd::Store<urd::sequence<ygg::ColumnLayout>>> inputs,
                                                  std::span<const urd::index<ygg::Column>> variable_order,
                                                  std::span<const urd::index<ygg::Column>> output_order);

/// Whether `plan` and `other` join inputs of the same columns in the same variable and output orders.
[[nodiscard]] bool matches(const urd::data<GenericJoinPlan>& plan, const urd::data<GenericJoinPlan>& other);

/// Distances from `sources` to `targets` over `edges`, written to the column `distance_column`.
urd::data<DistancePlan> make_distance_plan(std::span<const ygg::ColumnLayout> sources,
                                           std::span<const ygg::ColumnLayout> edges,
                                           std::span<const ygg::ColumnLayout> targets,
                                           urd::index<ygg::Column> distance_column);

/// The number of fields of a vertex, k.
[[nodiscard]] inline size_t tuple_size(const urd::data<DistancePlan>& plan) noexcept { return plan.source_columns.size(); }

/// The number of fields of a vertex, k.
[[nodiscard]] inline size_t arity(const urd::data<DistancePlan>& plan) noexcept { return plan.source_columns.size(); }
}  // namespace runir::kr::relational

#endif
