// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_DATALOG_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/datalog/inputs/semantics/bind.hpp"
#include "runir/kr/datalog/outputs/declarations.hpp"
#include "runir/kr/datalog/outputs/syntax/feature_view.hpp"
#include "runir/kr/datalog/semantics/incremental/evaluator.hpp"
#include "runir/kr/datalog/syntax/repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/units.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/features/semantics/values.hpp"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/elements/view.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/formalism/free_relations.hpp>
#include <yggdrasil/formalism/values.hpp>

namespace runir::kr::datalog::outputs
{

/// A Datalog feature's key: its program (its heads share a unit).
template<OutputCategory Category>
using Key = ProgramView;

template<OutputCategory Category>
struct Unit;

/// A program's unit (docs/evaluation/datalog.rst): its evaluator, made on first use, which keeps its heads' rows and
/// changes.
template<>
struct Unit<runir::kr::features::RelationTag>
{
    ProgramView key;
    std::optional<runir::kr::datalog::incremental::Evaluator> evaluator;
    urd::Store<urd::sequence<ygg::uint_t>> row;  ///< The input row being read.

    explicit Unit(ProgramView key_) : key(key_) {}

    template<typename Values>
    std::span<const ygg::uint_t> read_row(const Values& values)
    {
        row.clear();
        for (const auto value : values)
            row.push_back(ygg::decode_value<ygg::uint_t>(value));
        return std::span<const ygg::uint_t>(row);
    }
};

using Units = runir::kr::features::Units<Categories, Key, Unit>;

template<tyr::TaskKind Kind>
using Context = runir::kr::features::UnitContext<Units, Kind>;

/// A Datalog feature's unit is its program's.
template<OutputCategory Category>
Key<Category> key(ConcreteFeatureView<Category> feature)
{ return feature.program(); }

/// A program is static where every input is.
template<OutputCategory Category>
bool is_static(const Unit<Category>& unit)
{
    return std::ranges::all_of(unit.key.inputs(), [](auto input) { return input.is_static(); });
}

/// A program's unit from its inputs' rows (keeping what an update needs in Delta mode).
template<tyr::TaskKind Kind>
void initialize(Unit<runir::kr::features::RelationTag>& unit, Context<Kind>& language_context)
{
    const auto& context = language_context.second;
    const auto program = unit.key;
    if (!unit.evaluator)
    {
        auto outputs = urd::Store<urd::sequence<runir::kr::datalog::RelationSymbolView>> {};
        for (const auto output : program.outputs())
            outputs.push_back(output);
        auto static_slots = urd::Store<urd::sequence<std::size_t>> {};
        const auto inputs = program.inputs();
        for (std::size_t slot = 0; const auto input : inputs)
        {
            if (input.is_static())
                static_slots.push_back(slot);
            ++slot;
        }
        unit.evaluator.emplace(language_context.first->scratch(), program.program(), outputs, static_slots);
    }
    auto& evaluator = unit.evaluator.value();
    const auto slots = program.inputs();
    evaluator.begin(false);
    for (std::size_t slot = 0; const auto input : slots)
    {
        if (evaluator.reads(slot))
            runir::kr::features::for_each_tuple(context.inputs().value(input.identifier()),
                                                [&](const auto& tuple)
                                                {
                                                    evaluator.input_row(slot, unit.read_row(tuple));
                                                    return true;
                                                });
        ++slot;
    }
    if (context.delta())
        evaluator.finish_initialize();
    else
        evaluator.finish_evaluate();
}

/// A program's unit from its inputs' changes; false where an input it reads does not know its change.
template<tyr::TaskKind Kind>
bool update(Unit<runir::kr::features::RelationTag>& unit, Context<Kind>& language_context)
{
    const auto& values = language_context.second.inputs();
    // NOLINTNEXTLINE(bugprone-unchecked-optional-access): value() is the check: initialize made the unit's evaluator.
    auto& evaluator = unit.evaluator.value();
    const auto slots = unit.key.inputs();
    for (std::size_t slot = 0; const auto input : slots)
        if (evaluator.reads(slot++) && !values.change(input.identifier()))
            return false;
    evaluator.begin(true);
    for (std::size_t slot = 0; const auto input : slots)
    {
        if (evaluator.reads(slot))
            // NOLINTNEXTLINE(bugprone-unchecked-optional-access): value() is the check: update returned above unless every input it reads knows its change.
            runir::kr::features::for_each_tuple_change(values.change(input.identifier()).value(),
                                                       [&](const auto& tuple, bool added) { evaluator.change_row(slot, added, unit.read_row(tuple)); });
        ++slot;
    }
    evaluator.finish_update();
    return true;
}

/// A relation feature's value and change: its head's rows and their change.
template<typename C>
runir::kr::features::Value<runir::kr::features::RelationTag> value(const Unit<runir::kr::features::RelationTag>& unit,
                                                                   urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C> feature)
// NOLINTNEXTLINE(bugprone-unchecked-optional-access): value() is the check: initialize made the unit's evaluator.
{ return unit.evaluator.value().result(feature.output()); }

template<typename C>
runir::kr::features::Change<runir::kr::features::RelationTag> delta(const Unit<runir::kr::features::RelationTag>& unit,
                                                                    urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C> feature)
// NOLINTNEXTLINE(bugprone-unchecked-optional-access): value() is the check: initialize made the unit's evaluator.
{ return &unit.evaluator.value().delta(feature.output()); }

}  // namespace runir::kr::datalog::outputs

/// Compiled once per task kind and category in src/kr/datalog/outputs/semantics/evaluation_instantiations.cpp (brokkr's
/// template rules): the hub (features::read) reaches them through declarations only.
extern template runir::kr::features::Read<runir::kr::features::RelationTag>
runir::kr::features::read_feature<tyr::GroundTag,
                                  runir::kr::features::RelationTag,
                                  runir::kr::datalog::outputs::Units,
                                  runir::kr::datalog::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>(
    runir::kr::datalog::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>,
    runir::kr::features::UnitContext<runir::kr::datalog::outputs::Units, tyr::GroundTag>&);
extern template runir::kr::features::Read<runir::kr::features::RelationTag>
runir::kr::features::read_feature<tyr::LiftedTag,
                                  runir::kr::features::RelationTag,
                                  runir::kr::datalog::outputs::Units,
                                  runir::kr::datalog::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>(
    runir::kr::datalog::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>,
    runir::kr::features::UnitContext<runir::kr::datalog::outputs::Units, tyr::LiftedTag>&);

#endif
