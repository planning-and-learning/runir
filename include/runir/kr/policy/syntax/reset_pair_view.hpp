// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_RESET_PAIR_VIEW_HPP_
#define RUNIR_KR_POLICY_SYNTAX_RESET_PAIR_VIEW_HPP_

#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/policy/syntax/reset_pair_data.hpp"

#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{
template<typename V>
struct view_mixin<runir::kr::policy::ResetPair, V>
{
    auto before() const noexcept { return member<&record_of<V>::before>(*this); }

    auto after() const noexcept { return member<&record_of<V>::after>(*this); }
};
}  // namespace urd

/// A reset pair: (:prec before after).
template<>
struct fmt::formatter<runir::kr::policy::ResetPairView> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::ResetPairView& value, fmt::format_context& context) const;
};

#endif
