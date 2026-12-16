// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_REGISTER_VALUES_BUILDER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_REGISTER_VALUES_BUILDER_HPP_

#include "runir/kr/description_logic/semantics/register_values_data.hpp"
#include "runir/kr/description_logic/semantics/register_values_view.hpp"

#include <cstddef>
#include <optional>
#include <ranges>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/object_builder.hpp>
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
    urd::Store<urd::sequence<std::optional<urd::child<tyr::formalism::Object, ::tyr::formalism::Repository>>>> concept_values;
    urd::Store<urd::sequence<std::optional<
        std::pair<urd::child<tyr::formalism::Object, ::tyr::formalism::Repository>, urd::child<tyr::formalism::Object, ::tyr::formalism::Repository>>>>>
        role_values;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"concept_values", &builder::concept_values>, urd::field<"role_values", &builder::role_values>> {}; }
};

}  // namespace urd

namespace runir::kr::description_logic::semantics
{

/// Replace a register builder's values with source's, each object as its key, retaining buffers. Each value
/// is written at its position after it is read, so a view of the builder itself leaves it as it is.
template<RegisterValuesViewConcept R>
urd::builder<RegisterValues, DenotationRepository>& assign(urd::builder<RegisterValues, DenotationRepository>& built, R source)
{
    const auto concept_values = source.template values<ConceptTag>();
    built.concept_values.resize(std::ranges::size(concept_values));
    auto concept_at = std::size_t { 0 };
    for (const auto& value : concept_values)
        urd::assign(built.concept_values[concept_at++], value);
    const auto role_values = source.template values<RoleTag>();
    built.role_values.resize(std::ranges::size(role_values));
    auto role_at = std::size_t { 0 };
    for (const auto& value : role_values)
        urd::assign(built.role_values[role_at++], value);
    built.index = {};
    return built;
}

}  // namespace runir::kr::description_logic::semantics

#endif
