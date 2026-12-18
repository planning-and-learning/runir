// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_RULE_VIEW_HPP_
#define RUNIR_KR_POLICY_SYNTAX_RULE_VIEW_HPP_

#include "runir/kr/datalog/outputs/syntax/feature_view.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/indexicals/outputs/syntax/feature_view.hpp"
#include "runir/kr/indexicals/syntax/register_view.hpp"
#include "runir/kr/measures/outputs/syntax/feature_view.hpp"
#include "runir/kr/policy/syntax/memory_state_view.hpp"
#include "runir/kr/policy/syntax/module_symbol_view.hpp"
#include "runir/kr/policy/syntax/order_term_view.hpp"
#include "runir/kr/policy/syntax/rule_data.hpp"
#include "runir/kr/policy/syntax/xcondition_view.hpp"
#include "runir/kr/policy/syntax/xeffect_view.hpp"
#include "runir/kr/relational/outputs/syntax/feature_view.hpp"

#include <concepts>
#include <fmt/base.h>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <variant>
#include <yggdrasil/formalism/declarations.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{
template<runir::kr::policy::RuleKind Kind, typename V>
struct view_mixin<runir::kr::policy::Rule<Kind>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto source() const noexcept { return self().template member<&urd::record_of<V>::source>(); }

    auto target() const noexcept
        requires runir::kr::policy::TransitionRuleKind<Kind>
    { return self().template member<&urd::record_of<V>::target>(); }

    auto conditions() const noexcept { return self().template member<&urd::record_of<V>::conditions>(); }

    auto feature() const noexcept
        requires(runir::kr::policy::BindingRuleKind<Kind> || std::same_as<Kind, runir::kr::policy::ActionTag>)
    { return self().template member<&urd::record_of<V>::feature>(); }

    auto slot() const noexcept
        requires runir::kr::policy::BindingRuleKind<Kind>
    { return self().template member<&urd::record_of<V>::slot>(); }

    auto effects() const noexcept
        requires runir::kr::policy::EffectRuleKind<Kind>
    { return self().template member<&urd::record_of<V>::effects>(); }

    auto order() const noexcept
        requires std::same_as<Kind, runir::kr::policy::ChooseTag>
    { return self().template member<&urd::record_of<V>::order>(); }

    const auto& action_name() const noexcept
        requires(std::same_as<Kind, runir::kr::policy::DoTag> || std::same_as<Kind, runir::kr::policy::ActionTag>
                 || std::same_as<Kind, runir::kr::policy::CruleTag>)
    { return self().template member<&urd::record_of<V>::action_name>(); }

    /// A concept rule's names of its action's original parameters, by position.
    const auto& argument_names() const noexcept
        requires std::same_as<Kind, runir::kr::policy::CruleTag>
    { return self().template member<&urd::record_of<V>::argument_names>(); }

    auto xconditions() const noexcept
        requires std::same_as<Kind, runir::kr::policy::CruleTag>
    { return self().template member<&urd::record_of<V>::xconditions>(); }

    auto xeffects() const noexcept
        requires std::same_as<Kind, runir::kr::policy::CruleTag>
    { return self().template member<&urd::record_of<V>::xeffects>(); }

    auto callee() const noexcept
        requires std::same_as<Kind, runir::kr::policy::CallTag>
    { return self().template member<&urd::record_of<V>::callee>(); }

    auto arguments() const noexcept
        requires(std::same_as<Kind, runir::kr::policy::DoTag> || std::same_as<Kind, runir::kr::policy::CallTag>)
    { return self().template member<&urd::record_of<V>::arguments>(); }
};
}  // namespace urd

/// A rule: (:kind its conditions, its kind's sections, its effects), one per line.
template<runir::kr::policy::RuleKind Kind>
struct fmt::formatter<runir::kr::policy::RuleView<Kind>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::RuleView<Kind>& value, fmt::format_context& context) const;
};

#endif
