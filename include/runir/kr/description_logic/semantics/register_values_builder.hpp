// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_REGISTER_VALUES_BUILDER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_REGISTER_VALUES_BUILDER_HPP_

#include "runir/kr/description_logic/semantics/register_values_data.hpp"
#include "runir/kr/description_logic/semantics/register_values_view.hpp"

#include <cstddef>
#include <optional>
#include <ranges>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace urd
{

/// The builder of RegisterValues: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::description_logic::semantics::RegisterValues, C>
{
    urd::key<runir::kr::description_logic::semantics::RegisterValues> index;
    urd::Store<urd::sequence<runir::kr::description_logic::semantics::RelationIdentifier>> values;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"values", &builder::values>> {}; }
};

}  // namespace urd

namespace runir::kr::description_logic::semantics
{

/// Replace a register builder's values with source's, retaining buffers.
template<RegisterValuesViewConcept R>
urd::builder<RegisterValues, DenotationRepository>& assign(urd::builder<RegisterValues, DenotationRepository>& built, R source)
{
    const auto values = source.values();
    built.values.resize(std::ranges::size(values));
    auto at = std::size_t { 0 };
    for (const auto value : values)
        built.values[at++] = value;
    built.index = {};
    return built;
}

}  // namespace runir::kr::description_logic::semantics

#endif
