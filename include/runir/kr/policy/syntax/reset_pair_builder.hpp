// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_RESET_PAIR_BUILDER_HPP_
#define RUNIR_KR_POLICY_SYNTAX_RESET_PAIR_BUILDER_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/policy/syntax/reset_pair_data.hpp"
#include "runir/kr/policy/syntax/reset_pair_view.hpp"

#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>

namespace urd
{

/// The builder of a reset pair: its features, each a child.
template<typename C>
struct builder<runir::kr::policy::ResetPair, C>
{
    urd::child<runir::kr::features::Feature<runir::kr::features::RelationTag>, C> before;
    urd::child<runir::kr::features::Feature<runir::kr::features::RelationTag>, C> after;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"before", &builder::before>, urd::field<"after", &builder::after>> {}; }
};

}  // namespace urd

#endif
