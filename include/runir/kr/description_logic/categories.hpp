// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_CATEGORIES_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_CATEGORIES_HPP_

#include <boost/mp11.hpp>
#include <concepts>

/// The categories of constructors: what an expression denotes (a set of objects, of object pairs, a truth value, a
/// number). The constructor components (propositional, arithmetic, measures) name them.
namespace runir::kr::description_logic
{

/**
 * Categories
 */

struct ConceptTag
{
    static constexpr auto name = "Concept";
    static constexpr auto keyword = "concept";
};

struct RoleTag
{
    static constexpr auto name = "Role";
    static constexpr auto keyword = "role";
};

struct BooleanTag
{
    static constexpr auto name = "Boolean";
    static constexpr auto keyword = "boolean";
};

struct NumericalTag
{
    static constexpr auto name = "Numerical";
    static constexpr auto keyword = "numerical";
};

/// The categories of DL's constructors: concepts and roles.
using CategoryTags = boost::mp11::mp_list<ConceptTag, RoleTag>;
static_assert(boost::mp11::mp_is_set<CategoryTags>::value, "runir::kr::description_logic::CategoryTags: each tag once");

/// The categories a generation grammar has non-terminals of: DL's.
using GrammarCategoryTags = CategoryTags;
using ConceptOrRoleTags = CategoryTags;
using BooleanOrNumericalTags = boost::mp11::mp_list<BooleanTag, NumericalTag>;
static_assert(boost::mp11::mp_is_set<BooleanOrNumericalTags>::value, "runir::kr::description_logic::BooleanOrNumericalTags: each tag once");

/// The categories of the values DL's denotation repository holds: its own, and the Boolean and numerical values of the
/// features (until they move to features).
using ValueCategoryTags = boost::mp11::mp_list<ConceptTag, RoleTag, BooleanTag, NumericalTag>;
static_assert(boost::mp11::mp_is_set<ValueCategoryTags>::value, "runir::kr::description_logic::ValueCategoryTags: each tag once");

template<typename T>
concept ValueCategoryTag = boost::mp11::mp_set_contains<ValueCategoryTags, T>::value;

template<typename T>
concept CategoryTag = ValueCategoryTag<T> && boost::mp11::mp_set_contains<CategoryTags, T>::value;

template<typename T>
concept ConceptOrRoleTag = CategoryTag<T>;

template<typename T>
concept BooleanOrNumericalTag = ValueCategoryTag<T> && boost::mp11::mp_set_contains<BooleanOrNumericalTags, T>::value;

}  // namespace runir::kr::description_logic

#endif
