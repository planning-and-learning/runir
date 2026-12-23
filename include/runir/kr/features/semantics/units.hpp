// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_UNITS_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_UNITS_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/context.hpp"
#include "runir/kr/features/semantics/incremental/delta.hpp"
#include "runir/kr/features/semantics/input_values.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/relational/declarations.hpp"
#include "tyr/formalism/relational/operations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <cstdint>
#include <exception>
#include <memory>
#include <optional>
#include <tuple>
#include <urd/elements/handle.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <yggdrasil/formalism/scratch_relation.hpp>

/// The units of the languages and the one loop that evaluates them (docs/evaluation/full-and-delta.rst).
namespace runir::kr::features
{

/// The unit of a language without an update of its own (indexicals, measures, arithmetic, propositional): its value
/// in the context it was evaluated in, the value before it, and the change between them. The hub updates it by
/// initializing it again and comparing the two values.
template<FeatureTag Category, typename Key>
struct Unit
{
    Key key;
    Value<Category> value {};
    Value<Category> previous {};
    incremental::Delta<Category> delta;

    explicit Unit(Key key_) : key(key_) {}

    /// Keeps the value as the one before, for initialize to write the next.
    void keep() { previous = value; }

    /// The change between the value before and the value.
    void compare() { delta.changed = previous != value; }

    [[nodiscard]] Value<Category> read() const { return value; }
};

/// A relation's: two scratch relations, swapped on each initialization (initialize draws its relation on first use, of
/// the unit's columns).
template<typename Key>
struct Unit<RelationTag, Key>
{
    Key key;
    std::optional<urd::handle<ygg::FreeScratchRelation>> value;
    std::optional<urd::handle<ygg::FreeScratchRelation>> previous;
    std::optional<incremental::Delta<RelationTag>> delta;

    explicit Unit(Key key_) : key(key_) {}

    void keep() { std::swap(previous, value); }

    void compare()
    {
        // NOLINTBEGIN(bugprone-unchecked-optional-access): value() is the check: draw made the value and the delta, keep the previous.
        delta.value().clear();
        runir::kr::relational::difference(value.value()->view(), previous.value()->view(), *delta.value().added);
        runir::kr::relational::difference(previous.value()->view(), value.value()->view(), *delta.value().removed);
        // NOLINTEND(bugprone-unchecked-optional-access)
    }

    /// A relation for initialize to write the value into: the one kept before where there is one, cleared.
    ygg::FreeScratchRelation& draw(ygg::FreeScratchRelations& scratch, std::span<const ygg::ColumnLayout> columns)
    {
        if (!value)
            value.emplace(scratch.draw(columns));
        if (!delta)
            delta.emplace(scratch, columns);
        (*value)->clear();
        return **value;
    }

    // NOLINTNEXTLINE(bugprone-unchecked-optional-access): value() is the check: a unit is read after draw made its value.
    [[nodiscard]] Value<RelationTag> read() const { return value.value()->view(); }
};

/// The units of a language, by key: per category of keys `Categories` (its outputs', or the categories its units are
/// made for), a unit `Unit<C>` per key `Key<C>`, made on first use. A unit stays where it is made (DL's units read
/// each other while they are evaluated).
template<typename Categories, template<typename> class Key, template<typename> class Unit>
class Units;

template<typename... Categories, template<typename> class Key, template<typename> class UnitOf>
class Units<boost::mp11::mp_list<Categories...>, Key, UnitOf>
{
public:
    /// A unit, the context it was last evaluated in (0: never), and the context its change into it starts at (0: no
    /// change is known).
    template<typename Category>
    struct Entry
    {
        explicit Entry(Key<Category> key) : unit(key) {}

        UnitOf<Category> unit;
        std::uint64_t last = 0;
        std::uint64_t from = 0;
    };

    template<typename Category>
    using KeyOf = Key<Category>;

    /// The category of a key type (the keys of the categories are distinct types).
    template<typename K>
    using CategoryOf = boost::mp11::mp_at<boost::mp11::mp_list<Categories...>, boost::mp11::mp_find<boost::mp11::mp_list<Key<Categories>...>, K>>;

private:
    template<typename Category>
    using Entries = urd::Store<urd::map<Key<Category>, Entry<Category>>, urd::stable_refs>;

    ygg::FreeScratchRelations m_scratch;  ///< The units' relations; outlives them (declared first).
    std::tuple<Entries<Categories>...> m_entries;

public:
    [[nodiscard]] ygg::FreeScratchRelations& scratch() noexcept { return m_scratch; }

    /// The entry of a key of Category, made on first use.
    template<typename Category>
    Entry<Category>& entry(Key<Category> key)
    {
        // Built in its node: moving a unit (its variant) out of a temporary trips GCC 15's -Wmaybe-uninitialized.
        return std::get<Entries<Category>>(m_entries).try_emplace(key, key).first->second;
    }
};

/// What a language evaluates its units in: its units, to read another of its units (docs: context.read(key)), and the
/// context.
template<typename Units, tyr::TaskKind Kind>
using UnitContext = std::pair<std::shared_ptr<Units>, Context<Kind>>;

/// The loop (docs: "The loop"): a unit is read as it is where it was evaluated in this context (or is static and was
/// evaluated: its change, empty, starts at the previous context), updated where it was evaluated in the evaluator's
/// previous context and its update succeeds (Delta mode), and initialized otherwise. A unit whose evaluation throws
/// forgets its last context.
template<typename Category, typename Units, tyr::TaskKind Kind>
auto& read(UnitContext<Units, Kind>& context, typename Units::template KeyOf<Category> key)
{
    auto& entry = context.first->template entry<Category>(key);
    const auto identifier = context.second.identifier();
    const auto previous = context.second.previous();
    if (entry.last == identifier)
        return entry;
    if (entry.last != 0 && is_static(entry.unit))
    {
        entry.from = context.second.delta() ? previous : 0;
        return entry;
    }
    const auto updatable = context.second.delta() && entry.last != 0 && entry.last == previous;
    auto updated = false;
    try
    {
        if (updatable)
            updated = update(entry.unit, context);
        if (!updated)
            initialize(entry.unit, context);
    }
    catch (...)
    {
        entry.last = 0;
        throw;
    }
    entry.last = identifier;
    entry.from = updated ? previous : 0;
    return entry;
}

/// A hub unit's update: initialized again, compared with the value before.
template<FeatureTag Category, typename Key, typename Units, tyr::TaskKind Kind>
bool update(Unit<Category, Key>& unit, UnitContext<Units, Kind>& context)
{
    unit.keep();
    initialize(unit, context);
    unit.compare();
    return true;
}

/// A hub unit's value and change.
template<FeatureTag Category, typename Key, typename Concrete>
Value<Category> value(const Unit<Category, Key>& unit, Concrete /*feature*/)
{ return unit.read(); }

template<FeatureTag Category, typename Key, typename Concrete>
Change<Category> delta(const Unit<Category, Key>& unit, Concrete /*feature*/)
{
    if constexpr (std::same_as<Category, RelationTag>)
        // NOLINTNEXTLINE(bugprone-unchecked-optional-access): value() is the check: a relation unit's delta is drawn with its value.
        return &unit.delta.value();
    else
        return unit.delta;
}

/// A feature's read through one of its unit's keys: the unit's value, and its change where it starts at the
/// evaluator's previous context.
template<tyr::TaskKind Kind, FeatureTag Category, typename Units, typename Concrete, typename K>
Read<Category> read_key(Concrete feature, K unit_key, UnitContext<Units, Kind>& context)
{
    auto& entry = read<typename Units::template CategoryOf<K>>(context, unit_key);
    if (entry.from != 0 && entry.from == context.second.previous())
        return Read<Category> { value(entry.unit, feature), delta(entry.unit, feature) };
    return Read<Category> { value(entry.unit, feature), std::nullopt };
}

/// Where a feature's key is one of several (DL: a concept's or a role's), through the one it holds.
template<tyr::TaskKind Kind, FeatureTag Category, typename Units, typename Concrete, typename... Ks>
Read<Category> read_key(Concrete feature, std::variant<Ks...> unit_key, UnitContext<Units, Kind>& context)
{
    return std::visit([&](auto held) { return read_key<Kind, Category>(feature, held, context); }, unit_key);
}

/// A feature's read in a context: through its unit, key(feature).
template<tyr::TaskKind Kind, FeatureTag Category, typename Units, typename Concrete>
Read<Category> read_feature(Concrete feature, UnitContext<Units, Kind>& context)
{ return read_key<Kind, Category>(feature, key(feature), context); }

}  // namespace runir::kr::features

#endif
