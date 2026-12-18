// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_SYNTAX_ARGUMENT_BUILDER_HPP_
#define RUNIR_KR_INDEXICALS_SYNTAX_ARGUMENT_BUILDER_HPP_

#include "runir/kr/indexicals/syntax/argument_data.hpp"
#include "runir/kr/indexicals/syntax/argument_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Argument: its record's members, each the counterpart of its record's.
template<runir::kr::features::BooleanOrNumericalTag Category, typename C>
struct builder<runir::kr::indexicals::Argument<Category>, C>
{
    urd::key<runir::kr::indexicals::Argument<Category>> index;
    urd::flat_string name;
    ::runir::kr::features::ArgumentIdentifier<Category> identifier;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"name", &builder::name>, urd::field<"identifier", &builder::identifier>> {}; }
};

template<typename C>
struct builder<runir::kr::indexicals::Argument<runir::kr::features::RelationTag>, C>
{
    urd::key<runir::kr::indexicals::Argument<runir::kr::features::RelationTag>> index;
    urd::flat_string name;
    ygg::uint_t arity {};
    ::runir::kr::features::ArgumentIdentifier<runir::kr::features::RelationTag> identifier;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"name", &builder::name>, urd::field<"arity", &builder::arity>, urd::field<"identifier", &builder::identifier>> {}; }
};

}  // namespace urd

#endif
