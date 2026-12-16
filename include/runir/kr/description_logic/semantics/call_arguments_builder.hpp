// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_CALL_ARGUMENTS_BUILDER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_CALL_ARGUMENTS_BUILDER_HPP_

#include "runir/kr/description_logic/semantics/call_arguments_data.hpp"
#include "runir/kr/description_logic/semantics/call_arguments_view.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace urd
{

/// The builder of CallArguments: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::description_logic::semantics::CallArguments, C>
{
    urd::key<runir::kr::description_logic::semantics::CallArguments> index;
    urd::Store<urd::sequence<runir::kr::description_logic::semantics::RelationIdentifier>> relation_arguments;
    urd::Store<urd::sequence<urd::child<runir::kr::description_logic::semantics::Denotation<runir::kr::features::BooleanTag>, ::runir::kr::description_logic::semantics::DenotationRepository>>>
        boolean_arguments;
    urd::Store<urd::sequence<urd::child<runir::kr::description_logic::semantics::Denotation<runir::kr::features::NumericalTag>, ::runir::kr::description_logic::semantics::DenotationRepository>>>
        numerical_arguments;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"relation_arguments", &builder::relation_arguments>,
                           urd::field<"boolean_arguments", &builder::boolean_arguments>,
                           urd::field<"numerical_arguments", &builder::numerical_arguments>> {};
    }
};

}  // namespace urd

#endif
