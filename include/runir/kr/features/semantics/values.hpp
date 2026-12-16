// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_VALUES_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_VALUES_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_view.hpp"
#include "runir/kr/features/declarations.hpp"

#include <concepts>
#include <cstddef>
#include <ranges>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/object_view.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <array>
#include <stdexcept>
#include <variant>
#include <yggdrasil/formalism/canonicalization.hpp>
#include <yggdrasil/formalism/free_relations.hpp>
#include <yggdrasil/formalism/values.hpp>
#include <yggdrasil/formalism/relation_view_concepts.hpp>

namespace runir::kr::features
{

/// The categories whose values are sets a rule binds a register from: objects (a concept feature's) or pairs of objects
/// (a role feature's).
template<typename Category>
concept BindingCategory = std::same_as<Category, runir::kr::description_logic::ConceptTag> || std::same_as<Category, runir::kr::description_logic::RoleTag>;

/// An element of a binding category's value: an object, or a pair of objects.
template<BindingCategory Category>
using Element = std::conditional_t<std::same_as<Category, runir::kr::description_logic::ConceptTag>,
                                   tyr::formalism::ObjectView,
                                   std::pair<tyr::formalism::ObjectView, tyr::formalism::ObjectView>>;

template<BindingCategory Category>
using ElementList = urd::Store<urd::sequence<Element<Category>>, urd::contiguous>;

/// A set of objects: whether it contains an object, and its objects.
template<typename V>
concept ObjectSetConcept = requires(const V& value, urd::index<tyr::formalism::Object> object) {
    { value.contains(object) } -> std::same_as<bool>;
    { value.views() } -> std::ranges::forward_range;
} && std::same_as<std::ranges::range_value_t<decltype(std::declval<const V&>().views())>, Element<runir::kr::description_logic::ConceptTag>>;

/// A set of pairs of objects: whether it contains a pair, and its pairs.
template<typename V>
concept ObjectPairSetConcept = requires(const V& value, urd::index<tyr::formalism::Object> source, urd::index<tyr::formalism::Object> target) {
    { value.contains(source, target) } -> std::same_as<bool>;
    { value.views() } -> std::ranges::forward_range;
} && std::same_as<std::ranges::range_value_t<decltype(std::declval<const V&>().views())>, Element<runir::kr::description_logic::RoleTag>>;

/// The value a feature of a category evaluates to, in each form evaluation returns it (interned, or built in place),
/// read with urd::visit_view.
template<FeatureTag Category>
struct ValueOf
{
    using type = std::variant<runir::kr::description_logic::semantics::DenotationView<Category>, runir::kr::description_logic::semantics::DenotationBuilderView<Category>>;
};

/// A set of object tuples, in each language's form: a DL concept's or role's denotation, or a relation (a query's).
template<>
struct ValueOf<RelationTag>
{
    using type = std::variant<runir::kr::description_logic::semantics::DenotationView<runir::kr::description_logic::ConceptTag>,
                              runir::kr::description_logic::semantics::DenotationBuilderView<runir::kr::description_logic::ConceptTag>,
                              runir::kr::description_logic::semantics::DenotationView<runir::kr::description_logic::RoleTag>,
                              runir::kr::description_logic::semantics::DenotationBuilderView<runir::kr::description_logic::RoleTag>,
                              ygg::FreeRelationView,
                              ygg::FreeRelationBuilderView>;
};

template<FeatureTag Category>
using Value = typename ValueOf<Category>::type;

/// The set of Category's elements that a relation of Category's arity (a query's or a Datalog head's rows) holds, read as
/// a DL denotation of Category is: whether it contains an element, and its elements.
// ponytail: the elements are materialized on construction; read the rows lazily if relation-form sets get large.
template<BindingCategory Category, typename Relation>
class RelationElements
{
public:
    RelationElements(const Relation& relation, const tyr::formalism::Repository& objects) : m_relation(&relation)
    {
        constexpr auto arity = std::same_as<Category, runir::kr::description_logic::ConceptTag> ? std::size_t { 1 } : std::size_t { 2 };
        if (relation.arity() != arity)
            throw std::logic_error("RelationElements: the relation's arity is not its category's.");
        const auto object = [&](ygg::Value value) { return urd::resolve(urd::index<tyr::formalism::Object>(static_cast<ygg::uint_t>(value)), objects); };
        for (const auto row : relation.rows())
            ygg::with_values(row,
                             [&](const auto& values)
                             {
                                 const auto it = std::ranges::begin(values);
                                 if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
                                     m_elements.push_back(object(it[0]));
                                 else
                                     m_elements.push_back({ object(it[0]), object(it[1]) });
                             });
    }

    [[nodiscard]] bool contains(urd::index<tyr::formalism::Object> object) const
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    { return m_relation->contains(std::array { ygg::encode_value(object) }); }

    [[nodiscard]] bool contains(urd::index<tyr::formalism::Object> source, urd::index<tyr::formalism::Object> target) const
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    { return m_relation->contains(std::array { ygg::encode_value(source), ygg::encode_value(target) }); }

    [[nodiscard]] const ElementList<Category>& views() const noexcept { return m_elements; }

    [[nodiscard]] bool empty() const noexcept { return m_elements.empty(); }

private:
    const Relation* m_relation;
    ElementList<Category> m_elements;
};

/// Whether a value form is a relation (a query's or a Datalog head's rows).
template<typename Form>
concept RelationForm = std::same_as<Form, ygg::FreeRelationView> || std::same_as<Form, ygg::FreeRelationBuilderView>;

/// Calls `visit` with a set of object tuples as a set of Category's elements: a DL denotation of Category as it is, a
/// relation through RelationElements (`objects` resolves its objects). The parser admits only features of Category's
/// arity where a rule binds from them, so a DL denotation of the other category is a logic error.
template<BindingCategory Category, typename Visit>
decltype(auto) visit_elements(const Value<RelationTag>& value, const tyr::formalism::Repository& objects, Visit&& visit)
{
    using View = runir::kr::description_logic::semantics::DenotationView<Category>;
    using BuilderView = runir::kr::description_logic::semantics::DenotationBuilderView<Category>;
    using Result = std::invoke_result_t<Visit&, const View&>;
    return std::visit(
        [&](const auto& form) -> Result
        {
            using Form = std::remove_cvref_t<decltype(form)>;
            if constexpr (std::same_as<Form, View> || std::same_as<Form, BuilderView>)
                return visit(form);
            else if constexpr (RelationForm<Form>)
                return visit(RelationElements<Category, Form>(form, objects));
            else
                throw std::logic_error("visit_elements: a DL denotation of another category.");
        },
        value);
}

/// Calls `f(values)` with each tuple of a set of object tuples (its objects' values, a range of ygg::Value, in order)
/// until `f` returns false; whether every call returned true.
template<typename F>
bool for_each_tuple(const Value<RelationTag>& value, F&& f)
{
    return std::visit(
        [&](const auto& form) -> bool
        {
            using Form = std::remove_cvref_t<decltype(form)>;
            if constexpr (RelationForm<Form>)
            {
                for (const auto row : form.rows())
                    if (!ygg::with_values(row, [&](const auto& values) -> bool { return f(values); }))
                        return false;
            }
            else
                for (const auto element : form.views())
                {
                    if constexpr (requires { element.index(); })
                    {
                        if (!f(std::array { ygg::encode_value(element.index()) }))
                            return false;
                    }
                    else if (!f(std::array { ygg::encode_value(element.first.index()), ygg::encode_value(element.second.index()) }))
                        return false;
                }
            return true;
        },
        value);
}

/// Whether a set of object tuples has no tuple.
inline bool empty(const Value<RelationTag>& value)
{ return for_each_tuple(value, [](const auto&) { return false; }); }

/// Whether a set of object tuples contains the tuple of `values` (a sized range of ygg::Value; a tuple of another arity
/// is in none).
template<typename Values>
bool contains_tuple(const Value<RelationTag>& value, const Values& values)
{
    return std::visit(
        [&](const auto& form) -> bool
        {
            using Form = std::remove_cvref_t<decltype(form)>;
            const auto object = [&](std::size_t i)
            { return urd::index<tyr::formalism::Object>(static_cast<ygg::uint_t>(std::ranges::begin(values)[static_cast<std::ptrdiff_t>(i)])); };
            if constexpr (RelationForm<Form>)
                return form.contains(values);
            else if constexpr (requires { form.contains(object(0)); })
                return std::ranges::size(values) == 1 && form.contains(object(0));
            else
                return std::ranges::size(values) == 2 && form.contains(object(0), object(1));
        },
        value);
}

/// A Boolean or numerical feature's value (Value<BooleanTag> or Value<NumericalTag>), whichever form it is in.
template<typename... Forms>
auto value(const std::variant<Forms...>& value)
{
    return std::visit([](const auto& form) { return form.value(); }, value);
}

}  // namespace runir::kr::features

#endif
