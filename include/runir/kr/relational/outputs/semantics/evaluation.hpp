// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_RELATIONAL_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/units.hpp"
#include "runir/kr/features/semantics/units.hpp"
#include "runir/kr/relational/inputs/semantics/bind.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/relational/outputs/declarations.hpp"
#include "runir/kr/relational/outputs/syntax/feature_view.hpp"
#include "runir/kr/relational/expression/optimization/translation.hpp"
#include "runir/kr/task_context.hpp"

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <runir/kr/relational/semantics/incremental/query.hpp>
#include <urd/elements/view.hpp>
#include <urd/repr/maps/unordered_flat_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <yggdrasil/formalism/free_relations.hpp>

namespace runir::kr::policy
{
class Repository;
}

namespace runir::kr::relational::outputs
{

/// A relational feature's key: its query (equal queries share a unit).
template<OutputCategory Category>
using Key = runir::kr::relational::expression::QueryView<>;

template<OutputCategory Category>
struct Unit;

/// A query's unit (docs/evaluation/relational-expressions.rst): a leaf's rows (an input's, an atomic query's) and their
/// change, or the query's plan over the units of its leaves.
template<>
struct Unit<runir::kr::features::RelationTag>
{
    runir::kr::relational::expression::QueryView<> key;
    std::optional<runir::kr::relational::incremental::detail::QueryValue> rows;  ///< A leaf's.
    std::optional<runir::kr::relational::incremental::QueryEvaluator> plan;      ///< Otherwise its plan, made on first use,
    urd::Store<urd::sequence<runir::kr::relational::expression::QueryView<>>> leaves;  ///< over these leaves' units.
    urd::Store<urd::sequence<ygg::FreeRelationBuilderView>> results;  ///< The leaves' rows, as the plan reads them.
    urd::Store<urd::sequence<std::pair<ygg::FreeRelationBuilderView, ygg::FreeRelationBuilderView>>> changes;  ///< Their changes.

    explicit Unit(runir::kr::relational::expression::QueryView<> key_) : key(key_) {}

    [[nodiscard]] ygg::FreeRelationBuilderView result() const
    {
        if (rows)
            return rows->result();
        return plan->result();
    }

    [[nodiscard]] const runir::kr::features::incremental::Delta<runir::kr::features::RelationTag>& delta() const
    {
        if (rows)
            return rows->delta();
        return plan->delta();
    }
};

using Units = runir::kr::features::Units<Categories, Key, Unit>;

template<tyr::TaskKind Kind>
using Context = runir::kr::features::UnitContext<Units, Kind>;

/// A relational feature's unit is its query's.
template<OutputCategory Category>
Key<Category> key(urd::index_view<ConcreteFeature<Category>, runir::kr::features::Repository> feature)
{ return feature.query(); }

/// Whether a query is a leaf of the plans: an atomic query or an input.
inline bool is_leaf(runir::kr::relational::expression::QueryView<> query)
{
    return std::visit(
        []<typename Tag>(runir::kr::relational::expression::QueryView<Tag>)
        {
            return runir::kr::relational::expression::is_atomic_state_tag_v<Tag> || runir::kr::relational::expression::is_atomic_goal_tag_v<Tag>
                   || runir::kr::relational::expression::QueryInputTag<Tag>;
        },
        query.variant());
}

/// A static query reads only what is the same in every state of a task: a static predicate's atoms, a goal's, a static
/// feature's value (an input as its bound feature). Its change stays empty: initialize clears every node's.
inline bool is_static(const Unit<runir::kr::features::RelationTag>& unit)
{ return unit.key.is_static(); }

/// Inserts a leaf's rows in the context: an atomic query's atoms (the state's, or a goal's of a polarity), an input's
/// bound value (a relation's tuples, a Boolean's empty row where it holds, a numerical's value).
template<tyr::TaskKind Kind, typename Tag>
void fill(runir::kr::relational::expression::QueryView<Tag> query, const runir::kr::features::Context<Kind>& context, ygg::FreeScratchRelation& rows)
{
    const auto insert = [&](auto atom) { rows.insert(atom.row().values() | std::views::transform([](auto object) { return ygg::encode_value(object); })); };
    if constexpr (runir::kr::relational::expression::is_atomic_state_tag_v<Tag>)
    {
        for (const auto atom : context.state().atoms(query.predicate()))
            insert(atom);
    }
    else if constexpr (runir::kr::relational::expression::is_atomic_goal_tag_v<Tag>)
    {
        for (const auto atom : context.state().context().task()->task().goal().template atoms<typename Tag::FactKind>(query.polarity(), query.predicate()))
            insert(atom);
    }
    else if constexpr (runir::kr::relational::expression::QueryInputTag<Tag>)
    {
        using Category = runir::kr::relational::expression::InputCategory<Tag>;
        const auto& value = context.inputs().value(query.input().identifier());
        if constexpr (std::same_as<Category, runir::kr::features::BooleanTag>)
        {
            if (value)
                rows.insert(std::span<const ygg::Value> {});
        }
        else if constexpr (std::same_as<Category, runir::kr::features::NumericalTag>)
        {
            const auto encoded = std::array { ygg::encode_value(value) };
            rows.insert(std::span<const ygg::Value>(encoded));
        }
        else
            runir::kr::features::for_each_tuple(value,
                                                [&](const auto& values)
                                                {
                                                    rows.insert(values);
                                                    return true;
                                                });
    }
    else
        throw std::logic_error("Relational evaluation: a query leaf is an atomic query or an input.");
}

/// A query's unit from the context: a leaf's rows, a plan from its leaves' rows (made on first use).
template<tyr::TaskKind Kind>
void initialize(Unit<runir::kr::features::RelationTag>& unit, Context<Kind>& language_context)
{
    auto& scratch = language_context.first->scratch();
    if (is_leaf(unit.key))
    {
        if (!unit.rows)
            unit.rows.emplace(scratch, runir::kr::relational::expression::schema_of(unit.key));
        unit.rows->m_delta.clear();
        unit.rows->m_result->clear();
        std::visit([&](auto query) { fill(query, language_context.second, *unit.rows->m_result); }, unit.key.variant());
        return;
    }
    if (!unit.plan)
    {
        auto translator = runir::kr::relational::expression::detail::QueryTranslator();
        const auto root = translator.translate(unit.key);
        for (const auto leaf : translator.leaves())
            unit.leaves.push_back(leaf);
        unit.plan.emplace(scratch, runir::kr::relational::compile_plan({ root }));
    }
    unit.results.clear();
    for (const auto leaf : unit.leaves)
        unit.results.push_back(runir::kr::features::read<runir::kr::features::RelationTag>(language_context, leaf).unit.result());
    unit.plan->initialize(unit.results);
}

/// A query's unit from the changes since its last context: a fluent or derived leaf from the state's atom changes of
/// its predicate, an input from its bound feature's change, a plan from its leaves' changes. False where a change is
/// unknown.
template<tyr::TaskKind Kind>
bool update(Unit<runir::kr::features::RelationTag>& unit, Context<Kind>& language_context)
{
    const auto& context = language_context.second;
    if (!is_leaf(unit.key))
    {
        unit.changes.clear();
        for (const auto leaf : unit.leaves)
        {
            const auto& entry = runir::kr::features::read<runir::kr::features::RelationTag>(language_context, leaf);
            if (entry.from == 0 || entry.from != context.previous())
                return false;
            unit.changes.push_back(entry.unit.delta().change());
        }
        unit.plan->update(unit.changes);
        return true;
    }
    auto& rows = *unit.rows;
    rows.m_delta.clear();
    return std::visit(
        [&]<typename Tag>(runir::kr::relational::expression::QueryView<Tag> query) -> bool
        {
            if constexpr (runir::kr::relational::expression::QueryInputTag<Tag>)
            {
                using Category = runir::kr::relational::expression::InputCategory<Tag>;
                const auto& known = context.inputs().change(query.input().identifier());
                if (!known)
                    return false;
                if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
                    runir::kr::features::for_each_tuple_change(*known,
                                                               [&](const auto& values, bool added) { rows.set(values, added); });
                else if (known->changed)
                {
                    // A Boolean's or numerical's leaf holds one row or none, which changes whole.
                    for (const auto row : rows.result().rows())
                        ygg::with_values(row, [&](const auto& values) { rows.m_delta.removed->insert(values); });
                    rows.m_result->clear();
                    fill(query, context, *rows.m_result);
                    for (const auto row : rows.result().rows())
                        ygg::with_values(row, [&](const auto& values) { rows.m_delta.added->insert(values); });
                }
                return true;
            }
            else if constexpr (std::same_as<Tag, runir::kr::relational::expression::AtomicStateTag<tyr::formalism::FluentTag>>
                               || std::same_as<Tag, runir::kr::relational::expression::AtomicStateTag<tyr::formalism::DerivedTag>>)
            {
                const auto& changes = context.changes();
                const auto apply = [&](const auto& atoms, bool added)
                {
                    for (const auto atom : atoms)
                        if (atom.predicate() == query.predicate())
                            rows.set(atom.row().values() | std::views::transform([](auto object) { return ygg::encode_value(object); }), added);
                };
                if constexpr (std::same_as<typename Tag::FactKind, tyr::formalism::FluentTag>)
                {
                    apply(changes.removed.fluent_atoms, false);
                    apply(changes.added.fluent_atoms, true);
                }
                else
                {
                    apply(changes.removed.derived_atoms, false);
                    apply(changes.added.derived_atoms, true);
                }
                return true;
            }
            else
                throw std::logic_error("Relational evaluation: a static leaf is not updated.");
        },
        unit.key.variant());
}

/// A relation feature's value and change: its query's rows and their change.
template<typename C>
runir::kr::features::Value<runir::kr::features::RelationTag> value(const Unit<runir::kr::features::RelationTag>& unit,
                                                                   urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C> /*feature*/)
{ return unit.result(); }

template<typename C>
runir::kr::features::Change<runir::kr::features::RelationTag> delta(const Unit<runir::kr::features::RelationTag>& unit,
                                                                    urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C> /*feature*/)
{ return &unit.delta(); }

}  // namespace runir::kr::relational::outputs

/// Compiled once per task kind and category in src/kr/relational/outputs/semantics/evaluation_instantiations.cpp (brokkr's
/// template rules): the hub (features::read) reaches them through declarations only.
extern template runir::kr::features::Read<runir::kr::features::RelationTag> runir::kr::features::read_feature<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::relational::outputs::Units, urd::index_view<runir::kr::relational::outputs::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>>(urd::index_view<runir::kr::relational::outputs::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::features::UnitContext<runir::kr::relational::outputs::Units, tyr::GroundTag>&);
extern template runir::kr::features::Read<runir::kr::features::RelationTag> runir::kr::features::read_feature<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::relational::outputs::Units, urd::index_view<runir::kr::relational::outputs::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>>(urd::index_view<runir::kr::relational::outputs::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::features::UnitContext<runir::kr::relational::outputs::Units, tyr::LiftedTag>&);

#endif
