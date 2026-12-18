// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_MEASURES_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/measures/inputs/semantics/bind.hpp"
#include "runir/kr/features/semantics/units.hpp"
#include "runir/kr/features/syntax/repository.hpp"
#include "runir/kr/features/semantics/units.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/measures/outputs/declarations.hpp"
#include "runir/kr/measures/outputs/syntax/feature_view.hpp"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/elements/view.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <variant>

namespace runir::kr::measures::outputs
{

/// Whether a set of object tuples is nonempty (b_nonempty), its number of tuples (n_count), or the least value in a
/// column (n_min).
template<typename V>
auto measure(V measure, const runir::kr::features::Value<runir::kr::features::RelationTag>& value)
{
    if constexpr (std::same_as<typename V::value_type, Measure<NonemptyTag>>)
        return !runir::kr::features::empty(value);
    else if constexpr (std::same_as<typename V::value_type, Measure<CountTag>>)
        return std::visit([](const auto& form) { return ygg::to_uint_t(std::ranges::size(form.rows())); }, value);
    else
        return runir::kr::features::least_value(value, measure.column());
}

template<OutputCategory Category>
using Key = urd::index_view<ConcreteFeature<Category>, runir::kr::features::Repository>;

template<OutputCategory Category>
using Unit = runir::kr::features::Unit<Category, Key<Category>>;

using Units = runir::kr::features::Units<Categories, Key, Unit>;

template<tyr::TaskKind Kind>
using Context = runir::kr::features::UnitContext<Units, Kind>;

/// A measure feature's unit is its own.
template<OutputCategory Category>
Key<Category> key(Key<Category> feature)
{ return feature; }

/// Static as its feature (is_static of its concrete feature).
template<OutputCategory Category>
bool is_static(const Unit<Category>& unit)
{ return is_static(unit.key); }

/// A measure feature's value: its input's value measured.
template<tyr::TaskKind Kind, OutputCategory Category>
void initialize(Unit<Category>& unit, Context<Kind>& language_context)
{
    const auto& context = language_context.second;
    unit.value = std::visit(
        [&](auto expression) { return static_cast<runir::kr::features::Value<Category>>(measure(expression, context.inputs().value(expression.operand().identifier()))); },
        unit.key.expression());
}

}  // namespace runir::kr::measures::outputs

/// Compiled once per task kind and category in src/kr/measures/outputs/semantics/evaluation_instantiations.cpp (brokkr's
/// template rules): the hub (features::read) reaches them through declarations only.
extern template runir::kr::features::Read<runir::kr::features::BooleanTag> runir::kr::features::read_feature<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::measures::outputs::Units, urd::index_view<runir::kr::measures::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>>(urd::index_view<runir::kr::measures::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, runir::kr::features::UnitContext<runir::kr::measures::outputs::Units, tyr::GroundTag>&);
extern template runir::kr::features::Read<runir::kr::features::NumericalTag> runir::kr::features::read_feature<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::measures::outputs::Units, urd::index_view<runir::kr::measures::outputs::ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>>(urd::index_view<runir::kr::measures::outputs::ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, runir::kr::features::UnitContext<runir::kr::measures::outputs::Units, tyr::GroundTag>&);
extern template runir::kr::features::Read<runir::kr::features::BooleanTag> runir::kr::features::read_feature<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::measures::outputs::Units, urd::index_view<runir::kr::measures::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>>(urd::index_view<runir::kr::measures::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, runir::kr::features::UnitContext<runir::kr::measures::outputs::Units, tyr::LiftedTag>&);
extern template runir::kr::features::Read<runir::kr::features::NumericalTag> runir::kr::features::read_feature<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::measures::outputs::Units, urd::index_view<runir::kr::measures::outputs::ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>>(urd::index_view<runir::kr::measures::outputs::ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, runir::kr::features::UnitContext<runir::kr::measures::outputs::Units, tyr::LiftedTag>&);

#endif
