// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_CHANGES_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_CHANGES_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/incremental/denotation_delta.hpp"
#include "runir/kr/features/declarations.hpp"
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
/// that produces the feature reports it (a reading language takes it instead of comparing the two values).
template<FeatureTag Category>
struct ChangeOf
{
    /// A Boolean or numerical feature: whether its value changed.
    using type = bool;
};

/// A set of object tuples: its added and removed tuples, in the producer's form (a DL denotation's elements, or a
/// relation's rows).
template<>
struct ChangeOf<RelationTag>
{
    using type = std::variant<const runir::kr::description_logic::semantics::incremental::DenotationDelta<runir::kr::description_logic::ConceptTag>*,
                              const runir::kr::description_logic::semantics::incremental::DenotationDelta<runir::kr::description_logic::RoleTag>*,
                              const runir::kr::relational::incremental::Delta*>;
};

template<FeatureTag Category>
using Change = typename ChangeOf<Category>::type;

/// Calls `f(element, added)` with each element of Category that a set of object tuples gained (`added`) or lost: a DL
/// denotation's elements as they are, a relation's rows resolved through `objects`. The parser admits only features of
/// Category's arity where they bind an input of Category, so a change of another arity is a logic error.
template<BindingCategory Category, typename F>
void for_each_element_change(const Change<RelationTag>& change, const tyr::formalism::Repository& objects, F&& f)
{
    using Own = const runir::kr::description_logic::semantics::incremental::DenotationDelta<Category>*;
    std::visit(
        [&](const auto& form)
        {
            using Form = std::remove_cvref_t<decltype(form)>;
            if constexpr (std::same_as<Form, Own>)
            {
                for (const auto& element : form->removed)
                    f(element, false);
                for (const auto& element : form->added)
                    f(element, true);
            }
            else if constexpr (std::same_as<Form, const runir::kr::relational::incremental::Delta*>)
            {
                const auto [added, removed] = form->change();
                const auto each = [&](const auto& relation, bool is_added)
                {
                    const auto elements = RelationElements<Category, std::remove_cvref_t<decltype(relation)>>(relation, objects);
                    for (const auto& element : elements.views())
                        f(element, is_added);
                };
                each(removed, false);
                each(added, true);
            }
            else
                throw std::logic_error("for_each_element_change: a DL denotation change of another category.");
        },
        change);
}

/// Calls `f(values, added)` with each tuple that a set of object tuples gained (`added`) or lost, its objects' values
/// (a range of ygg::Value) in order: the removed tuples first.
template<typename F>
void for_each_tuple_change(const Change<RelationTag>& change, F&& f)
{
    std::visit(
        [&](const auto& form)
        {
            using Form = std::remove_cvref_t<decltype(form)>;
            if constexpr (std::same_as<Form, const runir::kr::relational::incremental::Delta*>)
            {
                const auto [added, removed] = form->change();
                for (const auto row : removed.rows())
                    ygg::with_values(row, [&](const auto& values) { f(values, false); });
                for (const auto row : added.rows())
                    ygg::with_values(row, [&](const auto& values) { f(values, true); });
            }
            else
            {
                const auto each = [&](const auto& element, bool is_added)
                {
                    if constexpr (requires { element.index(); })
                        f(std::array { ygg::encode_value(element.index()) }, is_added);
                    else
                        f(std::array { ygg::encode_value(element.first.index()), ygg::encode_value(element.second.index()) }, is_added);
                };
                for (const auto& element : form->removed)
                    each(element, false);
                for (const auto& element : form->added)
                    each(element, true);
            }
        },
        change);
}

}  // namespace runir::kr::features

#endif
