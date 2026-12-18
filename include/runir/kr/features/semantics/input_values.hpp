// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_INPUT_VALUES_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_INPUT_VALUES_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/values.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <urd/store.hpp>

namespace runir::kr::features
{

/// A feature read in a context: its value, and its change from the context its unit was evaluated in before (none
/// where that change is not exact). The value of an input is its bound feature's read.
template<FeatureTag Category>
struct Read
{
    Value<Category> value;
    std::optional<Change<Category>> change;
};

/// The values of a language's inputs in one state, by input identifier (the bound feature's index): what a language
/// whose inputs need no conversion binds them into (its inputs' bind) and reads them from. Cleared for each state.
template<typename Categories = FeatureCategories>
class InputValuesOf;

template<typename... Categories>
class InputValuesOf<boost::mp11::mp_list<Categories...>>
{
    template<FeatureTag Category>
    using Values = urd::Store<urd::map<InputIdentifier<Category>, Read<Category>>, urd::dense>;

    std::tuple<Values<Categories>...> m_values;

    template<FeatureTag Category>
    [[nodiscard]] const Read<Category>& at(InputIdentifier<Category> identifier) const
    {
        const auto& values = std::get<Values<Category>>(m_values);
        if (!values.contains(identifier))
            throw std::logic_error("InputValues: an input is read before it is bound in the state.");
        return values.at(identifier);
    }

public:
    template<FeatureTag Category>
    [[nodiscard]] bool contains(InputIdentifier<Category> identifier) const
    { return std::get<Values<Category>>(m_values).contains(identifier); }

    template<FeatureTag Category>
    void assign(InputIdentifier<Category> identifier, Value<Category> value, std::optional<Change<Category>> change)
    { std::get<Values<Category>>(m_values).insert_or_assign(identifier, Read<Category> { std::move(value), std::move(change) }); }

    template<FeatureTag Category>
    [[nodiscard]] const Value<Category>& value(InputIdentifier<Category> identifier) const
    { return at(identifier).value; }

    template<FeatureTag Category>
    [[nodiscard]] const std::optional<Change<Category>>& change(InputIdentifier<Category> identifier) const
    { return at(identifier).change; }

    /// Another state: no input is bound.
    void clear()
    {
        std::apply([](auto&... values) { (values.clear(), ...); }, m_values);
    }
};

using InputValues = InputValuesOf<>;

/// Where a language whose inputs need no conversion binds them: a context of it, or the state a kind of its contexts
/// shares (its evaluation's source_inputs(), target_inputs(), call_inputs()).
template<typename T>
concept InputTarget = requires(T& target) {
    { target.inputs() } -> std::same_as<InputValues&>;
};

}  // namespace runir::kr::features

#endif
