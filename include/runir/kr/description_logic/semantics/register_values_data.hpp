// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_REGISTER_VALUES_DATA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_REGISTER_VALUES_DATA_HPP_

#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/register_values_view_concepts.hpp"

#include <cista/containers/optional.h>
#include <cista/containers/pair.h>
#include <cista/containers/vector.h>
#include <cstddef>
#include <optional>
#include <tuple>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/object_view.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>
#include <yggdrasil/core/config.hpp>

namespace urd
{

template<>
struct data<runir::kr::description_logic::semantics::RegisterValues>
{
    urd::key<runir::kr::description_logic::semantics::RegisterValues> index;
    urd::Store<urd::sequence<urd::flat_optional<urd::index<tyr::formalism::Object>>>, urd::flat> concept_values;
    urd::Store<urd::sequence<urd::flat_optional<urd::flat_pair<urd::index<tyr::formalism::Object>, urd::index<tyr::formalism::Object>>>>, urd::flat>
        role_values;

    data() = default;

    data(urd::Store<urd::sequence<urd::flat_optional<urd::index<tyr::formalism::Object>>>, urd::flat> concept_values_,
         urd::Store<urd::sequence<urd::flat_optional<urd::flat_pair<urd::index<tyr::formalism::Object>, urd::index<tyr::formalism::Object>>>>, urd::flat>
             role_values_) :
        index(),
        concept_values(std::move(concept_values_)),
        role_values(std::move(role_values_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"concept_values", &data::concept_values>, urd::field<"role_values", &data::role_values>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::semantics::RegisterValues> key() const noexcept { return urd::key<runir::kr::description_logic::semantics::RegisterValues>(index); }
};

}  // namespace urd

namespace runir::kr::description_logic::semantics
{

template<typename C>
void assign_register(urd::data<RegisterValues>& data, RegisterIdentifier<ConceptTag> identifier, urd::index_view<tyr::formalism::Object, C> value)
{
    data.concept_values.at(static_cast<size_t>(static_cast<ygg::uint_t>(identifier.value))) = value.index();
    data.index = {};
}

template<typename C>
void assign_register(urd::data<RegisterValues>& data,
                     RegisterIdentifier<RoleTag> identifier,
                     const std::pair<urd::index_view<tyr::formalism::Object, C>, urd::index_view<tyr::formalism::Object, C>>& value)
{
    data.role_values.at(static_cast<size_t>(static_cast<ygg::uint_t>(identifier.value))) = ::cista::pair(value.first.index(), value.second.index());
    data.index = {};
}

namespace detail
{
/// Whether values (a register view's) read these stored values themselves: a view of the record being assigned.
template<typename Stored, typename Values>
bool reads(const Stored& stored, const Values& values) noexcept
{
    if constexpr (requires { values.base().data() == stored.data(); })
        return values.base().data() == stored.data();
    else
        return false;  // a builder's view reads its own values, never a record's
}
}  // namespace detail

/// Replace mutable values while retaining buffers and invalidating published identity. A view of `data` itself (its
/// values read from data's own storage) leaves them as they are.
template<RegisterValuesViewConcept R>
urd::data<RegisterValues>& assign(urd::data<RegisterValues>& data, R source)
{
    const auto concept_values = source.template values<ConceptTag>();
    if (!detail::reads(data.concept_values, concept_values))
    {
        data.concept_values.clear();
        using Value = typename decltype(data.concept_values)::value_type;
        for (const auto& value : concept_values)
            data.concept_values.push_back(value.has_value() ? Value(value->index()) : Value());
    }
    const auto role_values = source.template values<RoleTag>();
    if (!detail::reads(data.role_values, role_values))
    {
        data.role_values.clear();
        using Value = typename decltype(data.role_values)::value_type;
        for (const auto& value : role_values)
            data.role_values.push_back(value.has_value() ? Value(typename Value::value_type { value->first.index(), value->second.index() }) : Value());
    }
    data.index = {};
    return data;
}

}  // namespace runir::kr::description_logic::semantics

#endif
