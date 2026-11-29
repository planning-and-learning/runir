// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_REGISTER_VALUES_BUILDER_HPP_
#define RUNIR_KR_DL_SEMANTICS_REGISTER_VALUES_BUILDER_HPP_

#include "runir/kr/dl/semantics/register_values_data.hpp"
#include "runir/kr/dl/semantics/register_values_view.hpp"

#include <cstddef>
#include <optional>
#include <ranges>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/object_builder.hpp>
#include <urd/elements/builder.hpp>
#include <urd/elements/children.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of RegisterValues: its record's members, each in its built form (urd::built_t).
template<typename C>
struct builder<runir::kr::dl::semantics::RegisterValues, C>
{
    urd::key<runir::kr::dl::semantics::RegisterValues> index;
    urd::built_t<urd::flat_vector<urd::flat_optional<urd::index<tyr::formalism::Object>>>, ::tyr::formalism::Repository> concept_values;
    urd::built_t<urd::flat_vector<urd::flat_optional<urd::flat_pair<urd::index<tyr::formalism::Object>, urd::index<tyr::formalism::Object>>>>,
                 ::tyr::formalism::Repository>
        role_values;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"concept_values", &builder::concept_values>, urd::field<"role_values", &builder::role_values>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::concept_values, &builder::role_values> {}; }
};

}  // namespace urd

namespace runir::kr::dl::semantics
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
        urd::store(built.concept_values[concept_at++], value);
    const auto role_values = source.template values<RoleTag>();
    built.role_values.resize(std::ranges::size(role_values));
    auto role_at = std::size_t { 0 };
    for (const auto& value : role_values)
        urd::store(built.role_values[role_at++], value);
    built.index = {};
    return built;
}

}  // namespace runir::kr::dl::semantics

#endif
