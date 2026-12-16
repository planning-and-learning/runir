// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INPUT_VALUES_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INPUT_VALUES_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_view.hpp"

#include <cstddef>
#include <optional>
#include <tuple>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::kr::description_logic::semantics
{

namespace detail
{
[[noreturn]] void throw_unbound_input(std::size_t identifier);
}  // namespace detail

/// The values of the inputs a context binds: a denotation per input identifier of each category, as the feature hub
/// supplies them. A value is read through its own repository, which must outlive the table's use.
class InputValues
{
    template<CategoryTag Category>
    using Values = urd::Store<urd::sequence<std::optional<DenotationView<Category>>>>;

    std::tuple<Values<ConceptTag>, Values<RoleTag>> m_values;
    bool m_complete = false;

    template<CategoryTag Category>
    Values<Category>& values_of() noexcept
    { return std::get<boost::mp11::mp_find<CategoryTags, Category>::value>(m_values); }

public:
    template<CategoryTag Category>
    [[nodiscard]] const Values<Category>& values() const noexcept
    { return std::get<boost::mp11::mp_find<CategoryTags, Category>::value>(m_values); }

    template<CategoryTag Category>
    void assign(InputIdentifier<Category> identifier, DenotationView<Category> value)
    {
        auto& values = values_of<Category>();
        const auto position = static_cast<std::size_t>(static_cast<ygg::uint_t>(identifier.value));
        if (position >= values.size())
            values.resize(position + 1);
        values[position] = value;
    }

    template<CategoryTag Category>
    [[nodiscard]] bool contains(InputIdentifier<Category> identifier) const noexcept
    {
        const auto& values = this->values<Category>();
        const auto position = static_cast<std::size_t>(static_cast<ygg::uint_t>(identifier.value));
        return position < values.size() && values[position].has_value();
    }

    /// The value of a bound input; an unbound one throws.
    template<CategoryTag Category>
    [[nodiscard]] DenotationView<Category> at(InputIdentifier<Category> identifier) const
    {
        const auto& values = this->values<Category>();
        const auto position = static_cast<std::size_t>(static_cast<ygg::uint_t>(identifier.value));
        if (position >= values.size() || !values[position])
            detail::throw_unbound_input(position);
        return *values[position];
    }

    /// Copy another table's values, retaining buffers.
    void assign(const InputValues& other)
    {
        boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, CategoryTags>>(
            [&]<typename Category>(boost::mp11::mp_identity<Category> /*category*/)
            {
                auto& values = values_of<Category>();
                const auto& source = other.values<Category>();
                values.clear();
                for (const auto& value : source)
                    values.push_back(value);
            });
        m_complete = other.m_complete;
    }

    /// Whether every input its contexts read is bound (the binding layer filled them all): no input is bound lazily.
    [[nodiscard]] bool complete() const noexcept { return m_complete; }

    void mark_complete() noexcept { m_complete = true; }

    void clear() noexcept
    {
        std::apply([](auto&... values) { (values.clear(), ...); }, m_values);
        m_complete = false;
    }
};

}  // namespace runir::kr::description_logic::semantics

#endif
