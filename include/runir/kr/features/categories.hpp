// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_CATEGORIES_HPP_
#define RUNIR_KR_FEATURES_CATEGORIES_HPP_

#include "runir/kr/description_logic/categories.hpp"

#include <boost/mp11.hpp>
#include <concepts>

/// The categories of features: what a feature's value is. They are semantic categories, the same in every feature
/// language.
namespace runir::kr::features
{

/// The category of sets of object tuples of one arity: a DL concept's value (arity 1), a role's (arity 2), a query's
/// or a Datalog head's (its columns). The arity is a feature's, not the category's.
struct RelationTag
{
    static constexpr auto name = "Relation";
    static constexpr auto keyword = "relation";
};

struct BooleanTag
{
    static constexpr auto name = "Boolean";
    static constexpr auto keyword = "boolean";
};

/// The keyword of a truth value, as every language writes it.
constexpr const char* truth_value_keyword(bool value) noexcept { return value ? "true" : "false"; }

struct NumericalTag
{
    static constexpr auto name = "Numerical";
    static constexpr auto keyword = "numerical";
};

template<typename T>
concept FeatureTag = std::same_as<T, RelationTag> || std::same_as<T, BooleanTag> || std::same_as<T, NumericalTag>;

/// The feature categories a policy names features of.
using FeatureCategories = boost::mp11::mp_list<RelationTag, BooleanTag, NumericalTag>;

using BooleanOrNumericalTags = boost::mp11::mp_list<BooleanTag, NumericalTag>;

template<typename T>
concept BooleanOrNumericalTag = boost::mp11::mp_set_contains<BooleanOrNumericalTags, T>::value;

/// The categories of the values DL's denotation repository holds: DL's own, and the Boolean and numerical values of the
/// features (until they move to features).
using ValueCategoryTags =
    boost::mp11::mp_list<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::RoleTag, BooleanTag, NumericalTag>;
static_assert(boost::mp11::mp_is_set<ValueCategoryTags>::value, "runir::kr::features::ValueCategoryTags: each tag once");

template<typename T>
concept ValueCategoryTag = runir::kr::description_logic::ConceptOrRoleTag<T> || BooleanOrNumericalTag<T>;

}  // namespace runir::kr::features

#endif
