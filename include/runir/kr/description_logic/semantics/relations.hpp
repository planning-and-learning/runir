// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_RELATIONS_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_RELATIONS_HPP_

#include "runir/kr/description_logic/categories.hpp"
#include "runir/kr/features/semantics/value_builder.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/features/semantics/relations.hpp"

#include <array>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <urd/elements/copy.hpp>
#include <yggdrasil/formalism/canonicalization.hpp>
#include <yggdrasil/formalism/free_relations.hpp>
#include <yggdrasil/formalism/relation_view_concepts.hpp>
#include <yggdrasil/formalism/scratch_relation.hpp>
#include <yggdrasil/formalism/values.hpp>

/// A concept's or role's denotation is a yggdrasil free relation of object indices: a concept's of arity 1 (its
/// objects), a role's of arity 2 (its (source, target) pairs), its rows sorted, so a role's pairs of one source are a
/// range (its successors). These read and write them by their members.
namespace runir::kr::description_logic::semantics
{

using Object = urd::index<tyr::formalism::Object>;

/// A member of a concept's denotation (an object) or of a role's (a pair of objects).
template<ConceptOrRoleTag Category>
using Member = std::conditional_t<std::same_as<Category, ConceptTag>, Object, std::pair<Object, Object>>;

/// The arity of a concept's or role's relation.
template<ConceptOrRoleTag Category>
inline constexpr std::size_t arity_of = std::same_as<Category, ConceptTag> ? 1 : 2;

/// A relation's value of an object.
inline ygg::Value value_of(Object object) noexcept { return ygg::encode_value(object); }

/// The object a relation's value names.
inline Object object_of(ygg::Value value) noexcept { return ygg::decode_value<Object>(value); }

/// A member's values, a row of its category's relation.
inline std::array<ygg::Value, 1> values_of(Object object) noexcept { return { value_of(object) }; }

inline std::array<ygg::Value, 2> values_of(const std::pair<Object, Object>& pair) noexcept { return { value_of(pair.first), value_of(pair.second) }; }

/// Whether a relation holds a member.
template<ygg::RelationViewConcept<ygg::Schema> R>
bool contains(const R& relation, Object object)
{ return relation.contains(values_of(object)); }

template<ygg::RelationViewConcept<ygg::Schema> R>
bool contains(const R& relation, Object source, Object target)
{ return relation.contains(values_of(std::pair(source, target))); }

template<ygg::RelationViewConcept<ygg::Schema> R>
bool contains(const R& relation, const std::pair<Object, Object>& pair)
{ return relation.contains(values_of(pair)); }

/// The member of Category a row's values (a range of ygg::Value) name.
template<ConceptOrRoleTag Category, typename Values>
Member<Category> member_of(const Values& values)
{
    const auto it = std::ranges::begin(values);
    if constexpr (std::same_as<Category, ConceptTag>)
        return object_of(it[0]);
    else
        return std::pair(object_of(it[0]), object_of(it[1]));
}

/// Calls `f(member)` with each member of a relation of Category, in order.
template<ConceptOrRoleTag Category, ygg::RelationViewConcept<ygg::Schema> R, typename F>
void for_each_member(const R& relation, F&& f)
{
    for (const auto row : relation.rows())
        ygg::with_values(row, [&](const auto& values) { f(member_of<Category>(values)); });
}

/// The positions [first, last) of the rows of `source` in a role's relation (its successors, in order).
template<ygg::RelationViewConcept<ygg::Schema> R>
std::pair<std::size_t, std::size_t> successor_positions(const R& relation, Object source)
{
    const auto key = values_of(source);
    const auto rows = relation.rows();
    const auto range = relation.with_prefix(key);
    const auto first = static_cast<std::size_t>(std::ranges::distance(rows.begin(), range.begin()));
    return { first, first + static_cast<std::size_t>(std::ranges::distance(range)) };
}

/// The target of a role's row at a position.
template<ygg::RelationViewConcept<ygg::Schema> R>
Object target_at(const R& relation, std::size_t position)
{ return ygg::with_values(relation.rows()[position], [](const auto& values) { return object_of(std::ranges::begin(values)[1]); }); }

/// Calls `f(target)` with each target of `source` in a role's relation, in order.
template<ygg::RelationViewConcept<ygg::Schema> R, typename F>
void for_each_successor(const R& relation, Object source, F&& f)
{
    const auto key = values_of(source);
    for (const auto row : relation.with_prefix(key))
        ygg::with_values(row, [&](const auto& values) { f(object_of(std::ranges::begin(values)[1])); });
}

/// The number of targets of `source` in a role's relation.
template<ygg::RelationViewConcept<ygg::Schema> R>
std::size_t count_successors(const R& relation, Object source)
{
    const auto key = values_of(source);
    return static_cast<std::size_t>(std::ranges::distance(relation.with_prefix(key)));
}

/// An empty relation of Category's arity, drawn from `scratch`.
template<ConceptOrRoleTag Category>
urd::handle<ygg::FreeScratchRelation> draw(ygg::FreeScratchRelations& scratch)
{ return scratch.draw(runir::kr::features::relation_columns(arity_of<Category>)); }

/// Adds a member to a relation being built.
template<typename M>
void insert(ygg::FreeScratchRelation& relation, const M& member)
{ relation.insert(values_of(member)); }

/// Removes a member from a relation being built.
template<typename M>
void erase(ygg::FreeScratchRelation& relation, const M& member)
{ relation.erase(values_of(member)); }

/// Replaces a relation's rows by those of `source`.
template<ygg::RelationViewConcept<ygg::Schema> R>
void assign(ygg::FreeScratchRelation& relation, const R& source)
{
    relation.clear();
    for (const auto row : source.rows())
        ygg::with_values(row, [&](const auto& values) { relation.insert(values); });
}

}  // namespace runir::kr::description_logic::semantics

#endif
