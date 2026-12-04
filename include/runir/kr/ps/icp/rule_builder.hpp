// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_ICP_RULE_BUILDER_HPP_
#define RUNIR_KR_PS_ICP_RULE_BUILDER_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/ps/icp/rule_data.hpp"
#include "runir/kr/ps/icp/rule_view.hpp"

#include <optional>
#include <urd/elements/pack.hpp>
#include <urd/elements/children.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<runir::kr::ps::icp::BindingRuleKind Kind, typename C>
    requires std::is_same_v<Kind, runir::kr::ps::icp::LoadTag<runir::kr::ps::icp::RuleCategoryFor<Kind>>>
struct builder<runir::kr::ps::icp::Rule<Kind>, C>
{
    urd::key<runir::kr::ps::icp::Rule<Kind>> index;
    urd::child<runir::kr::ps::MemoryState<runir::kr::IcpFamilyTag>, C> source;
    urd::child<runir::kr::ps::MemoryState<runir::kr::IcpFamilyTag>, C> target;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteConditionTypes<runir::kr::IcpFamilyTag>, C>> conditions;
    urd::child<runir::kr::ps::Feature<runir::kr::IcpFamilyTag, runir::kr::ps::icp::RuleCategoryFor<Kind>>, C> feature;
    urd::child<runir::kr::dl::Register<runir::kr::ps::icp::RuleCategoryFor<Kind>>, ::runir::kr::dl::ConstructorRepository> slot;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteEffectTypes<runir::kr::IcpFamilyTag>, C>> effects;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &builder::source>,
                           urd::field<"target", &builder::target>,
                           urd::field<"conditions", &builder::conditions>,
                           urd::field<"feature", &builder::feature>,
                           urd::field<"slot", &builder::slot>,
                           urd::field<"effects", &builder::effects>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::ps::icp::Rule<runir::kr::ps::icp::CruleTag>, C>
{
    urd::key<runir::kr::ps::icp::Rule<runir::kr::ps::icp::CruleTag>> index;
    urd::child<runir::kr::ps::MemoryState<runir::kr::IcpFamilyTag>, C> source;
    urd::child<runir::kr::ps::MemoryState<runir::kr::IcpFamilyTag>, C> target;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteConditionTypes<runir::kr::IcpFamilyTag>, C>> conditions;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteEffectTypes<runir::kr::IcpFamilyTag>, C>> effects;
    urd::flat_string action_name;
    std::vector<urd::flat_string> argument_names;
    std::vector<urd::child<runir::kr::ps::icp::XCondition, C>> xconditions;
    std::vector<urd::child<runir::kr::ps::icp::XEffect, C>> xeffects;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &builder::source>,
                           urd::field<"target", &builder::target>,
                           urd::field<"conditions", &builder::conditions>,
                           urd::field<"effects", &builder::effects>,
                           urd::field<"action_name", &builder::action_name>,
                           urd::field<"argument_names", &builder::argument_names>,
                           urd::field<"xconditions", &builder::xconditions>,
                           urd::field<"xeffects", &builder::xeffects>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

}  // namespace urd

#endif
