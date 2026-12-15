// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_RULE_BUILDER_HPP_
#define RUNIR_KR_POLICY_SYNTAX_RULE_BUILDER_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/policy/syntax/rule_data.hpp"
#include "runir/kr/policy/syntax/rule_view.hpp"
#include "runir/kr/policy/syntax/xcondition_builder.hpp"
#include "runir/kr/policy/syntax/xeffect_builder.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace urd
{

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<runir::kr::policy::BindingRuleKind Kind, typename C>
    requires std::is_same_v<Kind, runir::kr::policy::LoadTag<runir::kr::policy::RuleCategoryFor<Kind>>>
struct builder<runir::kr::policy::Rule<Kind>, C>
{
    urd::key<runir::kr::policy::Rule<Kind>> index;
    urd::child<runir::kr::policy::MemoryState, C> source;
    urd::child<runir::kr::policy::MemoryState, C> target;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::ConditionTypes, C>>> conditions;
    urd::child<runir::kr::features::Feature<runir::kr::policy::RuleCategoryFor<Kind>>, C> feature;
    urd::child<runir::kr::dl::Register<runir::kr::policy::RuleCategoryFor<Kind>>, ::runir::kr::dl::ConstructorRepository> slot;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::EffectTypes, C>>> effects;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &builder::source>,
                           urd::field<"target", &builder::target>,
                           urd::field<"conditions", &builder::conditions>,
                           urd::field<"feature", &builder::feature>,
                           urd::field<"slot", &builder::slot>,
                           urd::field<"effects", &builder::effects>> {};
    }
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<runir::kr::policy::BindingRuleKind Kind, typename C>
    requires std::is_same_v<Kind, runir::kr::policy::ChooseTag<runir::kr::policy::RuleCategoryFor<Kind>>>
struct builder<runir::kr::policy::Rule<Kind>, C>
{
    urd::key<runir::kr::policy::Rule<Kind>> index;
    urd::child<runir::kr::policy::MemoryState, C> source;
    urd::child<runir::kr::policy::MemoryState, C> target;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::ConditionTypes, C>>> conditions;
    urd::child<runir::kr::features::Feature<runir::kr::policy::RuleCategoryFor<Kind>>, C> feature;
    urd::child<runir::kr::dl::Register<runir::kr::policy::RuleCategoryFor<Kind>>, ::runir::kr::dl::ConstructorRepository> slot;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::EffectTypes, C>>> effects;
    urd::Store<urd::sequence<urd::child<runir::kr::policy::OrderTerm, C>>> order;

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
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::Rule<runir::kr::policy::PolicyTag>, C>
{
    urd::key<runir::kr::policy::Rule<runir::kr::policy::PolicyTag>> index;
    urd::child<runir::kr::policy::MemoryState, C> source;
    urd::child<runir::kr::policy::MemoryState, C> target;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::ConditionTypes, C>>> conditions;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::EffectTypes, C>>> effects;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &builder::source>,
                           urd::field<"target", &builder::target>,
                           urd::field<"conditions", &builder::conditions>,
                           urd::field<"effects", &builder::effects>> {};
    }
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::Rule<runir::kr::policy::ControlTag>, C>
{
    urd::key<runir::kr::policy::Rule<runir::kr::policy::ControlTag>> index;
    urd::child<runir::kr::policy::MemoryState, C> source;
    urd::child<runir::kr::policy::MemoryState, C> target;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::ConditionTypes, C>>> conditions;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &builder::source>, urd::field<"target", &builder::target>, urd::field<"conditions", &builder::conditions>> {};
    }
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::Rule<runir::kr::policy::DoTag>, C>
{
    urd::key<runir::kr::policy::Rule<runir::kr::policy::DoTag>> index;
    urd::child<runir::kr::policy::MemoryState, C> source;
    urd::child<runir::kr::policy::MemoryState, C> target;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::ConditionTypes, C>>> conditions;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::EffectTypes, C>>> effects;
    urd::flat_string action_name;
    urd::Store<urd::sequence<urd::child<runir::kr::features::Feature<runir::kr::dl::ConceptTag>, C>>> arguments;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &builder::source>,
                           urd::field<"target", &builder::target>,
                           urd::field<"conditions", &builder::conditions>,
                           urd::field<"effects", &builder::effects>,
                           urd::field<"action_name", &builder::action_name>,
                           urd::field<"arguments", &builder::arguments>> {};
    }
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::Rule<runir::kr::policy::ActionTag>, C>
{
    urd::key<runir::kr::policy::Rule<runir::kr::policy::ActionTag>> index;
    urd::child<runir::kr::policy::MemoryState, C> source;
    urd::child<runir::kr::policy::MemoryState, C> target;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::ConditionTypes, C>>> conditions;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::EffectTypes, C>>> effects;
    urd::flat_string action_name;
    urd::child<runir::kr::features::Feature<runir::kr::features::QueryFeature>, C> query_feature;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &builder::source>,
                           urd::field<"target", &builder::target>,
                           urd::field<"conditions", &builder::conditions>,
                           urd::field<"effects", &builder::effects>,
                           urd::field<"action_name", &builder::action_name>,
                           urd::field<"query_feature", &builder::query_feature>> {};
    }
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::Rule<runir::kr::policy::CallTag>, C>
{
    urd::key<runir::kr::policy::Rule<runir::kr::policy::CallTag>> index;
    urd::child<runir::kr::policy::MemoryState, C> source;
    urd::child<runir::kr::policy::MemoryState, C> target;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::ConditionTypes, C>>> conditions;
    urd::child<runir::kr::policy::ModuleSymbol, C> callee;
    urd::Store<urd::sequence<urd::child_variant<
        boost::mp11::mp_transform_q<boost::mp11::mp_bind_front<runir::kr::features::Feature>, runir::kr::dl::CategoryTags>,
        C>>>
        arguments;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::EffectTypes, C>>> effects;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &builder::source>,
                           urd::field<"target", &builder::target>,
                           urd::field<"conditions", &builder::conditions>,
                           urd::field<"callee", &builder::callee>,
                           urd::field<"arguments", &builder::arguments>,
                           urd::field<"effects", &builder::effects>> {};
    }
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::Rule<runir::kr::policy::BacktrackTag>, C>
{
    urd::key<runir::kr::policy::Rule<runir::kr::policy::BacktrackTag>> index;
    urd::child<runir::kr::policy::MemoryState, C> source;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::ConditionTypes, C>>> conditions;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"source", &builder::source>, urd::field<"conditions", &builder::conditions>> {}; }
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::Rule<runir::kr::policy::CruleTag>, C>
{
    urd::key<runir::kr::policy::Rule<runir::kr::policy::CruleTag>> index;
    urd::child<runir::kr::policy::MemoryState, C> source;
    urd::child<runir::kr::policy::MemoryState, C> target;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::ConditionTypes, C>>> conditions;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::EffectTypes, C>>> effects;
    urd::flat_string action_name;
    urd::Store<urd::sequence<urd::flat_string>> argument_names;
    urd::Store<urd::sequence<urd::child<runir::kr::policy::XCondition, C>>> xconditions;
    urd::Store<urd::sequence<urd::child<runir::kr::policy::XEffect, C>>> xeffects;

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
};

}  // namespace urd

#endif
