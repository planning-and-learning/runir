// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_REGISTER_VALUES_DATA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_REGISTER_VALUES_DATA_HPP_

#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/register_values_view_concepts.hpp"

#include <cstddef>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>

namespace urd
{

template<>
struct data<runir::kr::description_logic::semantics::RegisterValues>
{
    urd::key<runir::kr::description_logic::semantics::RegisterValues> index;
    urd::Store<urd::sequence<runir::kr::description_logic::semantics::RelationIdentifier>, urd::flat> values;

    data() = default;

    explicit data(urd::Store<urd::sequence<runir::kr::description_logic::semantics::RelationIdentifier>, urd::flat> values_) :
        index(),
        values(std::move(values_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"values", &data::values>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::semantics::RegisterValues> key() const noexcept { return urd::key<runir::kr::description_logic::semantics::RegisterValues>(index); }
};

}  // namespace urd

namespace runir::kr::description_logic::semantics
{

/// Sets register `reg` to the relation `value`.
inline void assign_register(urd::data<RegisterValues>& data, runir::kr::features::RegisterIdentifier reg, RelationIdentifier value)
{
    data.values.at(static_cast<std::size_t>(ygg::uint_t(reg.value))) = value;
    data.index = {};
}

/// Replace mutable values while retaining buffers and invalidating published identity.
template<RegisterValuesViewConcept R>
urd::data<RegisterValues>& assign(urd::data<RegisterValues>& data, R source)
{
    const auto values = source.values();
    if constexpr (requires { values.data() == data.values.data(); })
    {
        if (values.data() == data.values.data())  // a view of data itself
        {
            data.index = {};
            return data;
        }
    }
    data.values.clear();
    for (const auto value : values)
        data.values.push_back(value);
    data.index = {};
    return data;
}

}  // namespace runir::kr::description_logic::semantics

#endif
