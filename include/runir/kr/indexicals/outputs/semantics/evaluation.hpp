// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_INDEXICALS_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/relations.hpp"
#include "runir/kr/features/semantics/units.hpp"
#include "runir/kr/features/semantics/value_builder.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/indexicals/outputs/syntax/feature_view.hpp"
#include "runir/kr/indexicals/syntax/repository.hpp"
#include "runir/kr/relational/declarations.hpp"
#include "runir/kr/relational/semantics/incremental/delta.hpp"
#include "tyr/formalism/relational/operations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <tuple>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/elements/view.hpp>
#include <urd/repr/maps/flat_map.hpp>
#include <urd/repr/maps/unordered_flat_map.hpp>
#include <urd/store.hpp>
#include <variant>

namespace runir::kr::indexicals::outputs
{

namespace detail
{

[[noreturn]] void throw_unbound_register(std::size_t index, std::size_t count);
[[noreturn]] void throw_unbound_argument(std::size_t index, std::size_t count);

}  // namespace detail

template<runir::kr::features::FeatureTag Category>
using Key = ConcreteFeatureView<Category>;

template<runir::kr::features::FeatureTag Category>
using Unit = runir::kr::features::Unit<Category, Key<Category>>;

using Units = runir::kr::features::Units<runir::kr::features::FeatureCategories, Key, Unit>;

template<tyr::TaskKind Kind>
using Context = runir::kr::features::UnitContext<Units, Kind>;

/// An indexical feature's unit is its own.
template<runir::kr::features::FeatureTag Category>
Key<Category> key(Key<Category> feature)
{ return feature; }

/// Registers and arguments change with the scope.
template<runir::kr::features::FeatureTag Category>
bool is_static(const Unit<Category>& /*unit*/)
{ return false; }

/// An indexical feature's value: its register's tuple (a relation of one row, or none while it is unbound), or its call
/// argument's value, copied into its unit.
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag Category>
void initialize(Unit<Category>& unit, Context<Kind>& language_context)
{
    const auto& context = language_context.second;
    std::visit(
        [&](auto reference)
        {
            using Reference = typename decltype(reference)::value_type;
            const auto column = static_cast<std::size_t>(ygg::uint_t(reference.identifier().value));
            if constexpr (std::same_as<Reference, Register>)
            {
                // Only a relation has registers (ReferenceTypesOf): checked on its own, so that the other units' bodies,
                // which have no draw, are discarded.
                if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
                {
                    const auto arity = static_cast<std::size_t>(reference.arity());
                    auto& relation = unit.draw(language_context.first->scratch(), runir::kr::features::relation_columns(arity));
                    urd::visit_view(context.registers(),
                                    [&](const auto& row)
                                    {
                                        const auto count = static_cast<std::size_t>(std::ranges::size(row.values()));
                                        if (column + arity >= count)
                                            detail::throw_unbound_register(column, count);
                                        if (!runir::kr::features::register_bound(row, column))
                                            return;
                                        auto tuple = urd::Store<urd::sequence<ygg::Value>>();
                                        for (std::size_t i = 0; i < arity; ++i)
                                            tuple.push_back(row.value(column + 1 + i));
                                        relation.insert(tuple);
                                    });
                }
            }
            else
            {
                urd::visit_view(context.arguments(),
                                [&](const auto& row)
                                {
                                    const auto count = static_cast<std::size_t>(std::ranges::size(row.values()));
                                    if (column >= count)
                                        detail::throw_unbound_argument(column, count);
                                    if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
                                    {
                                        const auto argument = runir::kr::features::relation_value(
                                            context.values(),
                                            runir::kr::features::RelationIdentifier(ygg::decode_value<ygg::uint_t>(row.value(column))));
                                        runir::kr::relational::assign(unit.draw(language_context.first->scratch(), argument.columns()), argument);
                                    }
                                    else
                                        unit.value = ygg::decode_value<runir::kr::features::Value<Category>>(row.value(column));
                                });
            }
        },
        unit.key.reference());
}

}  // namespace runir::kr::indexicals::outputs

/// Compiled once per task kind and category in src/kr/indexicals/outputs/semantics/evaluation_instantiations.cpp (brokkr's
/// template rules): the hub (features::read) reaches them through declarations only.
extern template runir::kr::features::Read<runir::kr::features::RelationTag>
runir::kr::features::read_feature<tyr::GroundTag,
                                  runir::kr::features::RelationTag,
                                  runir::kr::indexicals::outputs::Units,
                                  runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>(
    runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>,
    runir::kr::features::UnitContext<runir::kr::indexicals::outputs::Units, tyr::GroundTag>&);
extern template runir::kr::features::Read<runir::kr::features::BooleanTag>
runir::kr::features::read_feature<tyr::GroundTag,
                                  runir::kr::features::BooleanTag,
                                  runir::kr::indexicals::outputs::Units,
                                  runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>>(
    runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>,
    runir::kr::features::UnitContext<runir::kr::indexicals::outputs::Units, tyr::GroundTag>&);
extern template runir::kr::features::Read<runir::kr::features::NumericalTag>
runir::kr::features::read_feature<tyr::GroundTag,
                                  runir::kr::features::NumericalTag,
                                  runir::kr::indexicals::outputs::Units,
                                  runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>>(
    runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>,
    runir::kr::features::UnitContext<runir::kr::indexicals::outputs::Units, tyr::GroundTag>&);
extern template runir::kr::features::Read<runir::kr::features::RelationTag>
runir::kr::features::read_feature<tyr::LiftedTag,
                                  runir::kr::features::RelationTag,
                                  runir::kr::indexicals::outputs::Units,
                                  runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>(
    runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>,
    runir::kr::features::UnitContext<runir::kr::indexicals::outputs::Units, tyr::LiftedTag>&);
extern template runir::kr::features::Read<runir::kr::features::BooleanTag>
runir::kr::features::read_feature<tyr::LiftedTag,
                                  runir::kr::features::BooleanTag,
                                  runir::kr::indexicals::outputs::Units,
                                  runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>>(
    runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>,
    runir::kr::features::UnitContext<runir::kr::indexicals::outputs::Units, tyr::LiftedTag>&);
extern template runir::kr::features::Read<runir::kr::features::NumericalTag>
runir::kr::features::read_feature<tyr::LiftedTag,
                                  runir::kr::features::NumericalTag,
                                  runir::kr::indexicals::outputs::Units,
                                  runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>>(
    runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>,
    runir::kr::features::UnitContext<runir::kr::indexicals::outputs::Units, tyr::LiftedTag>&);

#endif
