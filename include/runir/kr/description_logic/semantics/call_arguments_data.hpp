// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_CALL_ARGUMENTS_DATA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_CALL_ARGUMENTS_DATA_HPP_

#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_storage.hpp"

#include <tuple>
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
struct data<runir::kr::description_logic::semantics::CallArguments>
{
    urd::key<runir::kr::description_logic::semantics::CallArguments> index;
    urd::Store<urd::sequence<urd::index<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::ConceptTag>>>, urd::flat> concept_arguments;
    urd::Store<urd::sequence<urd::index<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::RoleTag>>>, urd::flat> role_arguments;
    urd::Store<urd::sequence<urd::index<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::BooleanTag>>>, urd::flat> boolean_arguments;
    urd::Store<urd::sequence<urd::index<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::NumericalTag>>>, urd::flat> numerical_arguments;

    data() = default;

    data(urd::Store<urd::sequence<urd::index<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::ConceptTag>>>, urd::flat> concept_arguments_,
         urd::Store<urd::sequence<urd::index<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::RoleTag>>>, urd::flat> role_arguments_,
         urd::Store<urd::sequence<urd::index<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::BooleanTag>>>, urd::flat> boolean_arguments_,
         urd::Store<urd::sequence<urd::index<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::NumericalTag>>>, urd::flat> numerical_arguments_) :
        index(),
        concept_arguments(std::move(concept_arguments_)),
        role_arguments(std::move(role_arguments_)),
        boolean_arguments(std::move(boolean_arguments_)),
        numerical_arguments(std::move(numerical_arguments_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"concept_arguments", &data::concept_arguments>,
                           urd::field<"role_arguments", &data::role_arguments>,
                           urd::field<"boolean_arguments", &data::boolean_arguments>,
                           urd::field<"numerical_arguments", &data::numerical_arguments>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::semantics::CallArguments> key() const noexcept { return urd::key<runir::kr::description_logic::semantics::CallArguments>(index); }
};

}  // namespace urd

#endif
