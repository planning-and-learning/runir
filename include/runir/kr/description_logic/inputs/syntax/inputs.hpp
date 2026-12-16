// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_INPUTS_SYNTAX_INPUTS_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_INPUTS_SYNTAX_INPUTS_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"

#include <concepts>
#include <ranges>
#include <type_traits>
#include <urd/elements/concepts.hpp>
#include <urd/elements/view.hpp>
#include <variant>

namespace runir::kr::description_logic::inputs
{

namespace detail
{

/// A view of a record that declares its fields (urd::Fields).
template<typename V>
concept InputWalkRecordView = requires { typename urd::record_of<V>; } && urd::HasFields<urd::record_of<V>>;

/// A range of children: any range but text.
template<typename T>
concept InputWalkRange = std::ranges::range<T> && !std::same_as<std::remove_cvref_t<std::ranges::range_value_t<T>>, char>;

template<typename V>
inline constexpr bool is_input_view = false;
template<CategoryTag Category, typename C>
inline constexpr bool is_input_view<urd::index_view<Input<Category>, C>> = true;

}  // namespace detail

/// Calls `visit` with the view of every input an expression reads (each occurrence): through every field of a record,
/// the alternative of a variant, and every element of a range. Anything else (a number, a name, a planning symbol)
/// holds no record.
template<typename Value, typename Visit>
void for_each_input(const Value& value, Visit&& visit)
{
    if constexpr (detail::is_input_view<Value>)
        visit(value);
    else if constexpr (urd::StdVariant<Value>)
        std::visit([&](const auto& child) { for_each_input(child, visit); }, value);
    else if constexpr (detail::InputWalkRecordView<Value>)
        urd::for_each_field<urd::record_of<Value>>([&]<typename F>() { for_each_input(value.template member<F::member>(), visit); });
    else if constexpr (detail::InputWalkRange<Value>)
    {
        for (const auto& child : value)
            for_each_input(child, visit);
    }
}

}  // namespace runir::kr::description_logic::inputs

#endif
