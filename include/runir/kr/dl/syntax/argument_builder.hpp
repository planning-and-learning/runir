// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SYNTAX_ARGUMENT_BUILDER_HPP_
#define RUNIR_KR_DL_SYNTAX_ARGUMENT_BUILDER_HPP_

#include "runir/kr/dl/syntax/argument_data.hpp"
#include "runir/kr/dl/syntax/argument_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Argument: its record's members, each the counterpart of its record's.
template<runir::kr::dl::CategoryTag Category, typename C>
struct builder<runir::kr::dl::Argument<Category>, C>
{
    urd::key<runir::kr::dl::Argument<Category>> index;
    urd::flat_string name;
    ::runir::kr::dl::ArgumentIdentifier<Category> identifier;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"name", &builder::name>, urd::field<"identifier", &builder::identifier>> {}; }
};

}  // namespace urd

#endif
