// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_XCONDITION_VIEW_HPP_
#define RUNIR_KR_POLICY_SYNTAX_XCONDITION_VIEW_HPP_

#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/policy/syntax/xcondition_data.hpp"

#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{
template<typename V>
struct view_mixin<runir::kr::policy::XCondition, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto operation() const noexcept { return self().template member<&urd::record_of<V>::operation>(); }

    auto object() const noexcept { return self().template member<&urd::record_of<V>::object>(); }

    auto feature() const noexcept { return self().template member<&urd::record_of<V>::feature>(); }
};
}  // namespace urd

/// An x-condition on its own: its arguments arg<position>.
template<>
struct fmt::formatter<runir::kr::policy::XConditionView> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::XConditionView& value, fmt::format_context& context) const;
};

#endif
