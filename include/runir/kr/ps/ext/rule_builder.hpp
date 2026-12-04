// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_EXT_RULE_BUILDER_HPP_
#define RUNIR_KR_PS_EXT_RULE_BUILDER_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/ps/ext/rule_data.hpp"
#include "runir/kr/ps/ext/rule_view.hpp"

#include <optional>
#include <urd/elements/pack.hpp>
#include <urd/elements/children.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<runir::kr::ps::ext::BindingRuleKind Kind, typename C>
    requires std::is_same_v<Kind, runir::kr::ps::ext::LoadTag<runir::kr::ps::ext::RuleCategoryFor<Kind>>>
struct builder<runir::kr::ps::ext::Rule<Kind>, C>
{
    urd::key<runir::kr::ps::ext::Rule<Kind>> index;
    urd::child<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>, C> source;
    urd::child<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>, C> target;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteConditionTypes<runir::kr::ExtFamilyTag>, C>> conditions;
    urd::child<runir::kr::ps::Feature<runir::kr::ExtFamilyTag, runir::kr::ps::ext::RuleCategoryFor<Kind>>, C> feature;
    urd::child<runir::kr::dl::Register<runir::kr::ps::ext::RuleCategoryFor<Kind>>, ::runir::kr::dl::ConstructorRepository> slot;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteEffectTypes<runir::kr::ExtFamilyTag>, C>> effects;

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
template<runir::kr::ps::ext::BindingRuleKind Kind, typename C>
    requires std::is_same_v<Kind, runir::kr::ps::ext::ChooseTag<runir::kr::ps::ext::RuleCategoryFor<Kind>>>
struct builder<runir::kr::ps::ext::Rule<Kind>, C>
{
    urd::key<runir::kr::ps::ext::Rule<Kind>> index;
    urd::child<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>, C> source;
    urd::child<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>, C> target;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteConditionTypes<runir::kr::ExtFamilyTag>, C>> conditions;
    urd::child<runir::kr::ps::Feature<runir::kr::ExtFamilyTag, runir::kr::ps::ext::RuleCategoryFor<Kind>>, C> feature;
    urd::child<runir::kr::dl::Register<runir::kr::ps::ext::RuleCategoryFor<Kind>>, ::runir::kr::dl::ConstructorRepository> slot;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteEffectTypes<runir::kr::ExtFamilyTag>, C>> effects;
    std::vector<urd::child<runir::kr::ps::ext::OrderTerm, C>> order;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &builder::source>,
                           urd::field<"target", &builder::target>,
                           urd::field<"conditions", &builder::conditions>,
                           urd::field<"feature", &builder::feature>,
                           urd::field<"slot", &builder::slot>,
                           urd::field<"effects", &builder::effects>,
                           urd::field<"order", &builder::order>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::ps::ext::Rule<runir::kr::ps::ext::SketchTag>, C>
{
    urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::SketchTag>> index;
    urd::child<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>, C> source;
    urd::child<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>, C> target;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteConditionTypes<runir::kr::ExtFamilyTag>, C>> conditions;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteEffectTypes<runir::kr::ExtFamilyTag>, C>> effects;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &builder::source>,
                           urd::field<"target", &builder::target>,
                           urd::field<"conditions", &builder::conditions>,
                           urd::field<"effects", &builder::effects>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::ps::ext::Rule<runir::kr::ps::ext::DoTag>, C>
{
    urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::DoTag>> index;
    urd::child<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>, C> source;
    urd::child<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>, C> target;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteConditionTypes<runir::kr::ExtFamilyTag>, C>> conditions;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteEffectTypes<runir::kr::ExtFamilyTag>, C>> effects;
    urd::flat_string action_name;
    std::vector<urd::child<runir::kr::ps::Feature<runir::kr::ExtFamilyTag, runir::kr::dl::ConceptTag>, C>> arguments;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &builder::source>,
                           urd::field<"target", &builder::target>,
                           urd::field<"conditions", &builder::conditions>,
                           urd::field<"effects", &builder::effects>,
                           urd::field<"action_name", &builder::action_name>,
                           urd::field<"arguments", &builder::arguments>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::ps::ext::Rule<runir::kr::ps::ext::ActionTag>, C>
{
    urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::ActionTag>> index;
    urd::child<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>, C> source;
    urd::child<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>, C> target;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteConditionTypes<runir::kr::ExtFamilyTag>, C>> conditions;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteEffectTypes<runir::kr::ExtFamilyTag>, C>> effects;
    urd::flat_string action_name;
    urd::child<runir::kr::ps::Feature<runir::kr::ExtFamilyTag, runir::kr::ps::dl::QueryFeature>, C> query_feature;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &builder::source>,
                           urd::field<"target", &builder::target>,
                           urd::field<"conditions", &builder::conditions>,
                           urd::field<"effects", &builder::effects>,
                           urd::field<"action_name", &builder::action_name>,
                           urd::field<"query_feature", &builder::query_feature>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::ps::ext::Rule<runir::kr::ps::ext::CallTag>, C>
{
    urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::CallTag>> index;
    urd::child<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>, C> source;
    urd::child<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>, C> target;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteConditionTypes<runir::kr::ExtFamilyTag>, C>> conditions;
    urd::child<runir::kr::ps::ModuleSymbol<runir::kr::ExtFamilyTag>, C> callee;
    std::vector<urd::child_variant<boost::mp11::mp_transform_q<boost::mp11::mp_bind_front<runir::kr::ps::Feature, runir::kr::ExtFamilyTag>, runir::kr::dl::CategoryTags>, C>> arguments;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &builder::source>,
                           urd::field<"target", &builder::target>,
                           urd::field<"conditions", &builder::conditions>,
                           urd::field<"callee", &builder::callee>,
                           urd::field<"arguments", &builder::arguments>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::ps::ext::Rule<runir::kr::ps::ext::BacktrackTag>, C>
{
    urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::BacktrackTag>> index;
    urd::child<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>, C> source;
    std::vector<urd::child_variant<runir::kr::ps::detail::PsConcreteConditionTypes<runir::kr::ExtFamilyTag>, C>> conditions;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"source", &builder::source>, urd::field<"conditions", &builder::conditions>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

}  // namespace urd

#endif
