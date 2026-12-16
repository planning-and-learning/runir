// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_REGISTER_VALUES_VIEW_CONCEPTS_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_REGISTER_VALUES_VIEW_CONCEPTS_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"

#include <concepts>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <urd/elements/flat_containers_decl.hpp>

namespace runir::kr::description_logic::semantics
{

template<typename V>
concept RegisterValuesViewConcept =
    requires(const std::remove_reference_t<V>& values, RegisterIdentifier<ConceptTag> concept_id, RegisterIdentifier<RoleTag> role_id) {
        { values.context().template get<tyr::formalism::Repository>() } -> std::same_as<const tyr::formalism::Repository&>;
        values.template values<ConceptTag>();
        values.template values<RoleTag>();
        { values.at(concept_id).has_value() } -> std::same_as<bool>;
        requires std::same_as<std::remove_cvref_t<decltype(values.at(concept_id).value())>, tyr::formalism::ObjectView>;
        { values.at(role_id).has_value() } -> std::same_as<bool>;
        requires std::same_as<std::remove_cvref_t<decltype(values.at(role_id).value().first)>, tyr::formalism::ObjectView>;
        requires std::same_as<std::remove_cvref_t<decltype(values.at(role_id).value().second)>, tyr::formalism::ObjectView>;
    };

}  // namespace runir::kr::description_logic::semantics

#endif
