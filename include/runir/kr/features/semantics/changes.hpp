// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_CHANGES_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_CHANGES_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/incremental/delta.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/incremental/delta.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/relational/semantics/incremental/delta.hpp"

#include <array>
#include <concepts>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <urd/elements/view.hpp>
#include <variant>
#include <yggdrasil/formalism/canonicalization.hpp>
#include <yggdrasil/formalism/values.hpp>

namespace runir::kr::features
{

/// The change of a feature's value between the state its language entered before and the current one, as the language
/// that produces the feature reports it (a reading language takes it instead of comparing the two values): a Boolean's
/// or a numerical's delta.
template<FeatureTag Category>
struct ChangeOf
{
    using type = incremental::Delta<Category>;
};

/// A set of object tuples: the producer's delta, borrowed (a DL concept's or role's elements, or a relation's rows).
template<>
struct ChangeOf<RelationTag>
{
    using type = std::variant<const incremental::Delta<runir::kr::description_logic::ConceptTag>*,
                              const incremental::Delta<runir::kr::description_logic::RoleTag>*,
                              const incremental::Delta<RelationTag>*>;
};

template<FeatureTag Category>
using Change = typename ChangeOf<Category>::type;

namespace detail
{
/// A DL denotation's change: its elements as they are where it is of Category. The parser admits only features of
/// Category's arity where they bind an input of Category, so a change of another arity is a logic error.
template<BindingCategory Category, BindingCategory Own, typename F>
void element_changes(const incremental::Delta<Own>& delta, const tyr::formalism::Repository&, F& f)
{
    if constexpr (std::same_as<Category, Own>)
    {
        for (const auto& element : delta.removed)
            f(element, false);
        for (const auto& element : delta.added)
            f(element, true);
    }
    else
        throw std::logic_error("for_each_element_change: a DL denotation change of another category.");
}

/// A relation's change: its rows resolved through `objects`.
template<BindingCategory Category, typename F>
void element_changes(const incremental::Delta<RelationTag>& delta, const tyr::formalism::Repository& objects, F& f)
{
    const auto [added, removed] = delta.change();
    const auto each = [&](const auto& relation, bool is_added)
    {
        const auto elements = RelationElements<Category, std::remove_cvref_t<decltype(relation)>>(relation, objects);
        for (const auto& element : elements.views())
            f(element, is_added);
    };
    each(removed, false);
    each(added, true);
}

/// A DL denotation's change: each element as the values of its objects.
template<BindingCategory Own, typename F>
void tuple_changes(const incremental::Delta<Own>& delta, F& f)
{
    const auto each = [&](const auto& element, bool is_added)
    {
        if constexpr (std::same_as<Own, runir::kr::description_logic::ConceptTag>)
            f(std::array { ygg::encode_value(element.index()) }, is_added);
        else
            f(std::array { ygg::encode_value(element.first.index()), ygg::encode_value(element.second.index()) }, is_added);
    };
    for (const auto& element : delta.removed)
        each(element, false);
    for (const auto& element : delta.added)
        each(element, true);
}

/// A relation's change: its rows' values.
template<typename F>
void tuple_changes(const incremental::Delta<RelationTag>& delta, F& f)
{
    const auto [added, removed] = delta.change();
    for (const auto row : removed.rows())
        ygg::with_values(row, [&](const auto& values) { f(values, false); });
    for (const auto row : added.rows())
        ygg::with_values(row, [&](const auto& values) { f(values, true); });
}
}  // namespace detail

/// Calls `f(element, added)` with each element of Category that a set of object tuples gained (`added`) or lost: a DL
/// denotation's elements as they are, a relation's rows resolved through `objects`; the removed ones first.
template<BindingCategory Category, typename F>
void for_each_element_change(const Change<RelationTag>& change, const tyr::formalism::Repository& objects, F&& f)
{ std::visit([&](const auto* delta) { detail::element_changes<Category>(*delta, objects, f); }, change); }

/// Calls `f(values, added)` with each tuple that a set of object tuples gained (`added`) or lost, its objects' values
/// (a range of ygg::Value) in order: the removed tuples first.
template<typename F>
void for_each_tuple_change(const Change<RelationTag>& change, F&& f)
{ std::visit([&](const auto* delta) { detail::tuple_changes(*delta, f); }, change); }

}  // namespace runir::kr::features

#endif
