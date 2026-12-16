// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SEMANTICS_DENOTATION_VIEW_HPP_
#define RUNIR_SEMANTICS_DENOTATION_VIEW_HPP_

#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_builder.hpp"
#include "runir/kr/description_logic/semantics/denotation_data.hpp"

#include <cassert>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <tuple>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/object_view.hpp>
#include <tyr/formalism/repository.hpp>
#include <urd/bits.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/elements/view.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>
#include <yggdrasil/core/config.hpp>
#include <yggdrasil/formalism/declarations.hpp>
#include <fmt/ranges.h>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::description_logic::semantics
{

template<runir::kr::features::ValueCategoryTag Category>
struct DenotationElementType;

template<>
struct DenotationElementType<runir::kr::features::BooleanTag>
{
    using Type = bool;
};

template<>
struct DenotationElementType<runir::kr::features::NumericalTag>
{
    using Type = ygg::uint_t;
};

template<>
struct DenotationElementType<runir::kr::description_logic::ConceptTag>
{
    using Type = tyr::formalism::ObjectView;
};

template<>
struct DenotationElementType<runir::kr::description_logic::RoleTag>
{
    using Type = std::pair<tyr::formalism::ObjectView, tyr::formalism::ObjectView>;
};

template<runir::kr::features::ValueCategoryTag Category>
using DenotationElementView = typename DenotationElementType<Category>::Type;

template<runir::kr::features::ValueCategoryTag Category>
using DenotationElementViewList = urd::Store<urd::sequence<DenotationElementView<Category>>, urd::contiguous>;

}  // namespace runir::kr::description_logic::semantics

namespace urd
{
template<runir::kr::features::ValueCategoryTag Category, typename V>
struct view_mixin<runir::kr::description_logic::semantics::Denotation<Category>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto num_objects() const
        requires runir::kr::description_logic::ConceptOrRoleTag<Category>
    { return self().template member<&urd::record_of<V>::num_objects>(); }

    /// What it denotes, its words read in place (a stored record's, or a builder's), iterated as the views of its
    /// objects (a concept's) or of its pairs of objects (a role's).
    auto values() const
        requires runir::kr::description_logic::ConceptOrRoleTag<Category>
    { return self().template member<&urd::record_of<V>::values>(); }

    // Internal interface: raw values, bitsets and typed indices avoid constructing object views.

    /// A boolean's or a numerical's value (its field), or a concept's objects as the bits of its row.
    // One function, not an overload per category: functions() takes its address, which deduces the return type of every
    // overload of the name (see indices()).
    auto value() const
        requires(runir::kr::features::BooleanOrNumericalTag<Category> || std::same_as<Category, runir::kr::description_logic::ConceptTag>)
    {
        if constexpr (runir::kr::features::BooleanOrNumericalTag<Category>)
        {
            return self().template member<&urd::record_of<V>::value>();
        }
        else
        {
            using Layout = runir::kr::description_logic::semantics::detail::ConceptLayout;
            using Bitset = urd::bitset_span<const ygg::uint_t>;

            const auto bits = values().bits();
            return Bitset(bits.words().data(), Layout::num_bits(bits.num_objects()));
        }
    }

    auto value(urd::index<::tyr::formalism::Object> object) const
        requires(std::same_as<Category, runir::kr::description_logic::RoleTag>)
    {
        using Layout = runir::kr::description_logic::semantics::detail::RoleLayout;
        using Bitset = urd::bitset_span<const ygg::uint_t>;

        const auto bits = values().bits();
        assert(ygg::uint_t(object.value) < bits.num_objects());
        return Bitset(bits.words().data() + Layout::row_block_offset(object, bits.num_objects()), bits.num_objects());
    }

    /// Whether `object` is in a concept's denotation.
    [[nodiscard]] bool contains(urd::index<::tyr::formalism::Object> object) const
        requires(std::same_as<Category, runir::kr::description_logic::ConceptTag>)
    { return value().test(static_cast<ygg::uint_t>(object.value)); }

    /// Whether (source, target) is in a role's denotation.
    [[nodiscard]] bool contains(urd::index<::tyr::formalism::Object> source, urd::index<::tyr::formalism::Object> target) const
        requires(std::same_as<Category, runir::kr::description_logic::RoleTag>)
    { return value(source).test(static_cast<ygg::uint_t>(target.value)); }

    /// Typed indices borrowing only the bits, independently of the view and range wrappers.
    // One function, not an overload per category: functions() takes its address, which deduces the return type of every
    // overload, and AppleClang does not mangle requires-clauses, so a concept and a role overload would share a symbol.
    auto indices() const
        requires runir::kr::description_logic::ConceptOrRoleTag<Category>
    { return values().bits().elements(); }

    /// The targets of `source` (a role's row): only a role denotation has rows.
    [[nodiscard]] runir::kr::description_logic::semantics::detail::ObjectIndices indices(urd::index<tyr::formalism::Object> source) const
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    { return runir::kr::description_logic::semantics::detail::object_indices(value(source)); }

    // External interface: object views bound to the formalism repository, borrowing the bits and the repository.

    auto views() const
        requires runir::kr::description_logic::ConceptOrRoleTag<Category>
    { return urd::resolve(indices(), self().context().template get<tyr::formalism::Repository>()); }

    /// Objects reached from this source.
    auto views_from(tyr::formalism::ObjectView source) const
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    { return urd::resolve(indices(source.index()), self().context().template get<tyr::formalism::Repository>()); }

    static constexpr auto functions() noexcept
    {
        if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
        {
            using Self = const view_mixin&;
            return urd::Functions<urd::function<"indices", static_cast<decltype(std::declval<Self>().indices()) (view_mixin::*)() const>(&view_mixin::indices)>,
                                  urd::function<"views", &view_mixin::views>,
                                  urd::function<"value", static_cast<decltype(std::declval<Self>().value()) (view_mixin::*)() const>(&view_mixin::value)>,
                                  urd::function<"contains",
                                                static_cast<bool (view_mixin::*)(urd::index<tyr::formalism::Object>) const>(&view_mixin::contains),
                                                urd::arg<"object">>> {};
        }
        else if constexpr (std::same_as<Category, runir::kr::description_logic::RoleTag>)
        {
            using Self = const view_mixin&;
            return urd::Functions<urd::function<"indices", static_cast<decltype(std::declval<Self>().indices()) (view_mixin::*)() const>(&view_mixin::indices)>,
                                  urd::function<"indices",
                                                static_cast<decltype(std::declval<Self>().indices(std::declval<urd::index<tyr::formalism::Object>>())) (
                                                    view_mixin::*)(urd::index<tyr::formalism::Object>) const>(&view_mixin::indices),
                                                urd::arg<"source">>,
                                  urd::function<"views", &view_mixin::views>,
                                  urd::function<"views_from", &view_mixin::views_from, urd::arg<"source">>,
                                  urd::function<"value",
                                                static_cast<decltype(std::declval<Self>().value(std::declval<urd::index<tyr::formalism::Object>>())) (
                                                    view_mixin::*)(urd::index<tyr::formalism::Object>) const>(&view_mixin::value),
                                                urd::arg<"object">>,
                                  urd::function<"contains",
                                                static_cast<bool (view_mixin::*)(urd::index<tyr::formalism::Object>, urd::index<tyr::formalism::Object>) const>(
                                                    &view_mixin::contains),
                                                urd::arg<"source">,
                                                urd::arg<"target">>> {};
        }
        else
            return urd::Functions<> {};
    }
};
}  // namespace urd

namespace runir::kr::description_logic::semantics
{

/// The interned and borrowed representations share the denotation interface for this category.
template<typename V, typename Category>
concept DenotationViewConcept =
    runir::kr::features::ValueCategoryTag<Category>
    && (std::same_as<std::remove_cvref_t<V>, DenotationView<Category>> || std::same_as<std::remove_cvref_t<V>, DenotationBuilderView<Category>>);

}  // namespace runir::kr::description_logic::semantics

/// A denotation is written by its formatter, not as a range of its elements.
template<runir::kr::features::ValueCategoryTag Category, typename Char>
struct fmt::range_format_kind<urd::index_view<runir::kr::description_logic::semantics::Denotation<Category>, runir::kr::description_logic::semantics::DenotationRepository>, Char, void> :
    std::false_type
{
};

/// A denotation: true or false, a number, concept<bits>, or role{(source, target), ...}. Defined in
/// src/kr/description_logic/semantics/formatter.cpp.
template<runir::kr::features::ValueCategoryTag Category>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::semantics::Denotation<Category>, runir::kr::description_logic::semantics::DenotationRepository>> :
    ygg::without_format_spec
{
    fmt::format_context::iterator
    format(const urd::index_view<runir::kr::description_logic::semantics::Denotation<Category>, runir::kr::description_logic::semantics::DenotationRepository>& value,
           fmt::format_context& context) const;
};


#endif
