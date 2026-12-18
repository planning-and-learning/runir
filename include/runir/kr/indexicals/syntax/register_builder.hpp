// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_SYNTAX_REGISTER_BUILDER_HPP_
#define RUNIR_KR_INDEXICALS_SYNTAX_REGISTER_BUILDER_HPP_

#include "runir/kr/indexicals/syntax/register_data.hpp"
#include "runir/kr/indexicals/syntax/register_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Register: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::indexicals::Register, C>
{
    urd::key<runir::kr::indexicals::Register> index;
    urd::flat_string name;
    ygg::uint_t arity {};
    ::runir::kr::features::RegisterIdentifier identifier;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"name", &builder::name>, urd::field<"arity", &builder::arity>, urd::field<"identifier", &builder::identifier>> {}; }
};

}  // namespace urd

#endif
