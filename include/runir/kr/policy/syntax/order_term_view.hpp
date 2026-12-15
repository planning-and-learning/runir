// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_ORDER_TERM_VIEW_HPP_
#define RUNIR_KR_POLICY_SYNTAX_ORDER_TERM_VIEW_HPP_

#include "runir/kr/policy/syntax/order_term_data.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <urd/elements/flat_containers.hpp>

namespace urd
{
template<typename V>
struct view_mixin<runir::kr::policy::OrderTerm, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto direction() const noexcept { return self().template member<&urd::record_of<V>::direction>(); }

    auto feature() const noexcept { return self().template member<&urd::record_of<V>::feature>(); }
};
}  // namespace urd

#endif
