// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ATOMS_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_ATOMS_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/atoms/outputs/declarations.hpp"
#include "runir/kr/atoms/outputs/syntax/feature_view.hpp"
#include "runir/kr/atoms/syntax/repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/relations.hpp"
#include "runir/kr/features/semantics/units.hpp"

#include <concepts>
#include <ranges>
#include <stdexcept>
#include <tyr/planning/states/atom_delta.hpp>
#include <urd/elements/view.hpp>
#include <variant>

namespace runir::kr::atoms::outputs
{

template<OutputCategory Category>
using Key = ConcreteFeatureView<Category>;

template<OutputCategory Category>
using Unit = runir::kr::features::Unit<Category, Key<Category>>;

using Units = runir::kr::features::Units<Categories, Key, Unit>;

template<tyr::TaskKind Kind>
using Context = runir::kr::features::UnitContext<Units, Kind>;

/// An atoms feature's unit is its own.
template<OutputCategory Category>
Key<Category> key(Key<Category> feature)
{ return feature; }

/// Static as its feature: a static predicate's atoms in the state, every goal's.
template<OutputCategory Category>
bool is_static(const Unit<Category>& unit)
{ return is_static(unit.key); }

/// The values of an atom's row: its objects.
template<typename A>
auto row_values(A atom)
{
    return atom.row().values() | std::views::transform([](auto object) { return ygg::encode_value(object); });
}

/// An atoms feature's rows: its predicate's atoms in the state, or in the goal of its polarity.
template<tyr::TaskKind Kind>
void initialize(Unit<runir::kr::features::RelationTag>& unit, Context<Kind>& language_context)
{
    const auto& context = language_context.second;
    auto& rows = unit.draw(language_context.first->scratch(), runir::kr::features::relation_columns(arity(unit.key)));
    std::visit(
        [&]<typename Tag>(AtomView<Tag> atom)
        {
            if constexpr (is_atomic_state_tag_v<Tag>)
            {
                for (const auto held : context.state().atoms(atom.predicate()))
                    rows.insert(row_values(held));
            }
            else
            {
                for (const auto held : context.state().context().task()->task().goal().template atoms<TagFactKind<Tag>>(atom.polarity(), atom.predicate()))
                    rows.insert(row_values(held));
            }
        },
        unit.key.expression());
}

/// Applies the atoms of a predicate among `atoms`, added or removed, to the rows and their change.
template<typename Atoms, typename Predicate>
void apply(Unit<runir::kr::features::RelationTag>& unit, const Atoms& atoms, Predicate predicate, bool added)
{
    // NOLINTNEXTLINE(bugprone-unchecked-optional-access): value() is the check: initialize drew the unit's rows and delta.
    auto& rows = *unit.value.value();
    for (const auto atom : atoms)
    {
        if (atom.predicate() != predicate)
            continue;
        if (added)
        {
            rows.insert(row_values(atom));
            // NOLINTNEXTLINE(bugprone-unchecked-optional-access): value() is the check: initialize drew the unit's rows and delta.
            unit.delta.value().added->insert(row_values(atom));
        }
        else
        {
            // NOLINTNEXTLINE(bugprone-unchecked-optional-access): value() is the check: initialize drew the unit's rows and delta.
            unit.delta.value().removed->insert(row_values(atom));
            rows.erase(row_values(atom));
        }
    }
}

/// A fluent or derived predicate's atoms from the state's atom changes since the previous context (exact: an atom
/// added was not held before).
template<tyr::TaskKind Kind>
bool update(Unit<runir::kr::features::RelationTag>& unit, Context<Kind>& language_context)
{
    const auto& changes = language_context.second.changes();
    // NOLINTNEXTLINE(bugprone-unchecked-optional-access): value() is the check: initialize drew the unit's rows and delta.
    unit.delta.value().clear();
    std::visit(
        [&]<typename Tag>(AtomView<Tag> atom)
        {
            if constexpr (std::same_as<Tag, AtomicStateTag<tyr::formalism::FluentTag>>)
            {
                apply(unit, changes.removed.fluent_atoms, atom.predicate(), false);
                apply(unit, changes.added.fluent_atoms, atom.predicate(), true);
            }
            else if constexpr (std::same_as<Tag, AtomicStateTag<tyr::formalism::DerivedTag>>)
            {
                apply(unit, changes.removed.derived_atoms, atom.predicate(), false);
                apply(unit, changes.added.derived_atoms, atom.predicate(), true);
            }
            else
                throw std::logic_error("Atoms evaluation: a static atoms feature is not updated.");
        },
        unit.key.expression());
    return true;
}

}  // namespace runir::kr::atoms::outputs

/// Compiled once per task kind in src/kr/atoms/outputs/semantics/evaluation_instantiations.cpp (brokkr's template
/// rules): the hub (features::read) reaches them through declarations only.
extern template runir::kr::features::Read<runir::kr::features::RelationTag>
runir::kr::features::read_feature<tyr::GroundTag,
                                  runir::kr::features::RelationTag,
                                  runir::kr::atoms::outputs::Units,
                                  runir::kr::atoms::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>(
    runir::kr::atoms::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>,
    runir::kr::features::UnitContext<runir::kr::atoms::outputs::Units, tyr::GroundTag>&);
extern template runir::kr::features::Read<runir::kr::features::RelationTag>
runir::kr::features::read_feature<tyr::LiftedTag,
                                  runir::kr::features::RelationTag,
                                  runir::kr::atoms::outputs::Units,
                                  runir::kr::atoms::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>(
    runir::kr::atoms::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>,
    runir::kr::features::UnitContext<runir::kr::atoms::outputs::Units, tyr::LiftedTag>&);

#endif
