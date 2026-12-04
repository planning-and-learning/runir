// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_ICP_RULE_VIEW_HPP_
#define RUNIR_KR_PS_ICP_RULE_VIEW_HPP_

#include "runir/kr/dl/register_view.hpp"
#include "runir/kr/ps/dl/feature_view.hpp"
#include "runir/kr/ps/icp/rule_data.hpp"
#include "runir/kr/ps/icp/xcondition_view.hpp"
#include "runir/kr/ps/icp/xeffect_view.hpp"
#include "runir/kr/ps/memory_state_view.hpp"

#include <urd/elements/flat_containers.hpp>

namespace urd
{
template<runir::kr::ps::icp::RuleKind Kind, typename V>
struct view_mixin<runir::kr::ps::icp::Rule<Kind>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto source() const noexcept { return self().template member<&urd::record_of<V>::source>(); }

    auto target() const noexcept { return self().template member<&urd::record_of<V>::target>(); }

    auto conditions() const noexcept { return self().template member<&urd::record_of<V>::conditions>(); }

    auto feature() const noexcept
        requires runir::kr::ps::icp::BindingRuleKind<Kind>
    { return self().template member<&urd::record_of<V>::feature>(); }

    auto slot() const noexcept
        requires runir::kr::ps::icp::BindingRuleKind<Kind>
    { return self().template member<&urd::record_of<V>::slot>(); }

    auto effects() const noexcept { return self().template member<&urd::record_of<V>::effects>(); }

    const auto& action_name() const noexcept
        requires std::same_as<Kind, runir::kr::ps::icp::CruleTag>
    { return self().template member<&urd::record_of<V>::action_name>(); }

    const auto& argument_names() const noexcept
        requires std::same_as<Kind, runir::kr::ps::icp::CruleTag>
    { return self().template member<&urd::record_of<V>::argument_names>(); }

    auto xconditions() const noexcept
        requires std::same_as<Kind, runir::kr::ps::icp::CruleTag>
    { return self().template member<&urd::record_of<V>::xconditions>(); }

    auto xeffects() const noexcept
        requires std::same_as<Kind, runir::kr::ps::icp::CruleTag>
    { return self().template member<&urd::record_of<V>::xeffects>(); }
};
}  // namespace urd

#endif
