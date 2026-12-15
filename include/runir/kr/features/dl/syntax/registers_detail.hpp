// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_DL_SYNTAX_REGISTERS_DETAIL_HPP_
#define RUNIR_KR_FEATURES_DL_SYNTAX_REGISTERS_DETAIL_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/syntax/repository.hpp"

#include <concepts>
#include <ranges>
#include <type_traits>
#include <urd/elements/concepts.hpp>
#include <urd/elements/view.hpp>
#include <variant>

namespace runir::kr::features::dl::detail
{

template<runir::kr::dl::CategoryTag Category>
using RegisterConstructor = std::conditional_t<std::same_as<Category, runir::kr::dl::ConceptTag>,
                                               runir::kr::dl::Concept<runir::kr::dl::SemanticFamily, runir::kr::dl::RegisterTag>,
                                               runir::kr::dl::Role<runir::kr::dl::SemanticFamily, runir::kr::dl::RegisterTag>>;

template<runir::kr::dl::CategoryTag Category>
using RegisterConstructorView = urd::index_view<RegisterConstructor<Category>, runir::kr::dl::ConstructorRepository>;

/// A view of a record that declares its fields (urd::Fields).
template<typename V>
concept RecordView = requires { typename urd::record_of<V>; } && urd::HasFields<urd::record_of<V>>;

/// A range of children: any range but text.
template<typename T>
concept ChildRange = std::ranges::range<T> && !std::same_as<std::remove_cvref_t<std::ranges::range_value_t<T>>, char>;

template<typename T>
inline constexpr bool is_variant = false;
template<typename... Ts>
inline constexpr bool is_variant<std::variant<Ts...>> = true;

/// Whether `value` refers to the register `reg`: a register constructor of it; a record through any of its fields; a
/// variant through its alternative; a range through any element. Anything else (a number, a name, a planning symbol)
/// holds no record.
template<runir::kr::dl::CategoryTag Category, typename Value>
bool references_register(const Value& value, runir::kr::dl::RegisterIdentifier<Category> reg)
{
    if constexpr (std::same_as<Value, RegisterConstructorView<Category>>)
        return value.slot().identifier() == reg;
    else if constexpr (is_variant<Value>)
        return std::visit([&](const auto& child) { return references_register<Category>(child, reg); }, value);
    else if constexpr (RecordView<Value>)
    {
        auto result = false;
        urd::for_each_field<urd::record_of<Value>>([&]<typename F>()
                                                   { result = result || references_register<Category>(value.template member<F::member>(), reg); });
        return result;
    }
    else if constexpr (ChildRange<Value>)
    {
        for (const auto& child : value)
            if (references_register<Category>(child, reg))
                return true;
        return false;
    }
    else
        return false;
}

/// Whether a record is an indexical constructor: a register or an argument, of any category.
template<typename T>
inline constexpr bool is_indexical_record = false;
template<template<typename, typename> class Record, typename Family>
inline constexpr bool is_indexical_record<Record<Family, runir::kr::dl::RegisterTag>> = true;
template<template<typename, typename> class Record, typename Family, typename Category>
inline constexpr bool is_indexical_record<Record<Family, runir::kr::dl::ArgumentTag<Category>>> = true;

template<typename V>
inline constexpr bool is_indexical_view = false;
template<typename T, typename... Rest>
inline constexpr bool is_indexical_view<urd::index_view<T, Rest...>> = is_indexical_record<T>;

template<typename Value>
bool references_indexical(const Value& value)
{
    if constexpr (is_indexical_view<Value>)
        return true;
    else if constexpr (is_variant<Value>)
        return std::visit([](const auto& child) { return references_indexical(child); }, value);
    else if constexpr (RecordView<Value>)
    {
        auto result = false;
        urd::for_each_field<urd::record_of<Value>>([&]<typename F>() { result = result || references_indexical(value.template member<F::member>()); });
        return result;
    }
    else if constexpr (ChildRange<Value>)
    {
        for (const auto& child : value)
            if (references_indexical(child))
                return true;
        return false;
    }
    else
        return false;
}

}  // namespace runir::kr::features::dl::detail

#endif
