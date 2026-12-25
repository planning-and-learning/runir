// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_ORDER_TERM_VIEW_HPP_
#define RUNIR_KR_POLICY_SYNTAX_ORDER_TERM_VIEW_HPP_

#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/policy/syntax/order_term_data.hpp"

#include <urd/elements/flat_containers.hpp>

namespace urd
{
template<typename V>
struct view_mixin<runir::kr::policy::OrderTerm, V>
{
    auto direction() const noexcept { return member<&record_of<V>::direction>(*this); }

    auto feature() const noexcept { return member<&record_of<V>::feature>(*this); }
};
}  // namespace urd

#endif
