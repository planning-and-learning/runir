// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_CATEGORIES_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_CATEGORIES_HPP_

#include <boost/mp11.hpp>
#include <concepts>

/// The categories of DL's constructors: what a concept or a role denotes (a set of objects, of object pairs).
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

/// The categories of DL's constructors: concepts and roles.
using CategoryTags = boost::mp11::mp_list<ConceptTag, RoleTag>;
static_assert(boost::mp11::mp_is_set<CategoryTags>::value, "runir::kr::description_logic::CategoryTags: each tag once");

using ConceptOrRoleTags = CategoryTags;
template<typename T>
concept CategoryTag = boost::mp11::mp_set_contains<CategoryTags, T>::value;

template<typename T>
concept ConceptOrRoleTag = CategoryTag<T>;

}  // namespace runir::kr::description_logic

#endif
