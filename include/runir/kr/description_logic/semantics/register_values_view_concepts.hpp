// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_REGISTER_VALUES_VIEW_CONCEPTS_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_REGISTER_VALUES_VIEW_CONCEPTS_HPP_

#include "runir/kr/description_logic/semantics/declarations.hpp"

#include <concepts>
#include <ranges>
#include <type_traits>

namespace runir::kr::description_logic::semantics
{

/// A view of register values in any form: each register's relation, by position.
template<typename V>
concept RegisterValuesViewConcept = requires(const std::remove_reference_t<V>& values, runir::kr::features::RegisterIdentifier reg) {
    { values.values() } -> std::ranges::sized_range;
    { values.at(reg) } -> std::convertible_to<RelationIdentifier>;
};

}  // namespace runir::kr::description_logic::semantics

#endif
