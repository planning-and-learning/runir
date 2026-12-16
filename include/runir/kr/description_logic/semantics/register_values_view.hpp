// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_REGISTER_VALUES_VIEW_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_REGISTER_VALUES_VIEW_HPP_

#include "runir/kr/description_logic/semantics/register_values_data.hpp"
#include "runir/kr/description_logic/semantics/register_values_view_concepts.hpp"

#include <cstddef>
#include <ranges>
#include <stdexcept>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace urd
{
template<typename V>
struct view_mixin<runir::kr::description_logic::semantics::RegisterValues, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// Each register's relation, by position.
    auto values() const noexcept { return self().template member<&urd::record_of<V>::values>(); }

    /// The relation of register `reg` (std::out_of_range beyond its registers).
    runir::kr::description_logic::semantics::RelationIdentifier at(runir::kr::features::RegisterIdentifier reg) const
    {
        const auto registers = values();
        const auto position = static_cast<std::size_t>(ygg::uint_t(reg.value));
        if (position >= std::ranges::size(registers))
            throw std::out_of_range("RegisterValues::at: no such register");
        return registers[static_cast<std::ptrdiff_t>(position)];
    }

    static constexpr auto functions() noexcept { return urd::Functions<urd::function<"at", &view_mixin::at, urd::arg<"reg">>> {}; }
};

}  // namespace urd

#endif
