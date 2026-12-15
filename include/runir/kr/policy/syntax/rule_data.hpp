// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_RULE_DATA_HPP_
#define RUNIR_KR_POLICY_SYNTAX_RULE_DATA_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/policy/syntax/order_term_data.hpp"
#include "runir/kr/policy/syntax/xcondition_data.hpp"
#include "runir/kr/policy/syntax/xeffect_data.hpp"

#include <cista/containers/string.h>
#include <cista/containers/variant.h>
#include <cista/containers/vector.h>
#include <string>
#include <tuple>
#include <type_traits>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

template<runir::kr::policy::BindingRuleKind Kind>
    requires std::is_same_v<Kind, runir::kr::policy::LoadTag<runir::kr::policy::RuleCategoryFor<Kind>>>
struct data<runir::kr::policy::Rule<Kind>>
{
    urd::key<runir::kr::policy::Rule<Kind>> index;
    urd::index<runir::kr::policy::MemoryState> source;
    urd::index<runir::kr::policy::MemoryState> target;
    runir::kr::policy::ConditionList conditions;
    urd::index<runir::kr::features::Feature<runir::kr::policy::RuleCategoryFor<Kind>>> feature;
    urd::index<runir::kr::dl::Register<runir::kr::policy::RuleCategoryFor<Kind>>> slot;
    runir::kr::policy::EffectList effects;

    data() = default;

    // Registers live in the description-logic repository, hence the separate context parameter.
    data(urd::index<runir::kr::policy::MemoryState> source_,
         urd::index<runir::kr::policy::MemoryState> target_,
         runir::kr::policy::ConditionList conditions_,
         urd::index<runir::kr::features::Feature<runir::kr::policy::RuleCategoryFor<Kind>>> feature_,
         urd::index<runir::kr::dl::Register<runir::kr::policy::RuleCategoryFor<Kind>>> slot_,
         runir::kr::policy::EffectList effects_) :
        index(),
        source(source_),
        target(target_),
        conditions(std::move(conditions_)),
        feature(std::move(feature_)),
        slot(std::move(slot_)),
        effects(std::move(effects_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &data::source>,
                           urd::field<"target", &data::target>,
                           urd::field<"conditions", &data::conditions>,
                           urd::field<"feature", &data::feature>,
                           urd::field<"slot", &data::slot>,
                           urd::field<"effects", &data::effects>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::Rule<Kind>> key() const noexcept { return urd::key<runir::kr::policy::Rule<Kind>>(index); }
};

template<runir::kr::policy::BindingRuleKind Kind>
    requires std::is_same_v<Kind, runir::kr::policy::ChooseTag<runir::kr::policy::RuleCategoryFor<Kind>>>
struct data<runir::kr::policy::Rule<Kind>>
{
    urd::key<runir::kr::policy::Rule<Kind>> index;
    urd::index<runir::kr::policy::MemoryState> source;
    urd::index<runir::kr::policy::MemoryState> target;
    runir::kr::policy::ConditionList conditions;
    urd::index<runir::kr::features::Feature<runir::kr::policy::RuleCategoryFor<Kind>>> feature;
    urd::index<runir::kr::dl::Register<runir::kr::policy::RuleCategoryFor<Kind>>> slot;
    runir::kr::policy::EffectList effects;

    urd::Store<urd::sequence<urd::index<runir::kr::policy::OrderTerm>>, urd::flat> order;

    data() = default;

    // Registers live in the description-logic repository, hence the separate context parameter.
    data(urd::index<runir::kr::policy::MemoryState> source_,
         urd::index<runir::kr::policy::MemoryState> target_,
         runir::kr::policy::ConditionList conditions_,
         urd::index<runir::kr::features::Feature<runir::kr::policy::RuleCategoryFor<Kind>>> feature_,
         urd::index<runir::kr::dl::Register<runir::kr::policy::RuleCategoryFor<Kind>>> slot_,
         runir::kr::policy::EffectList effects_,
         urd::Store<urd::sequence<urd::index<runir::kr::policy::OrderTerm>>, urd::flat> order_) :
        index(),
        source(source_),
        target(target_),
        conditions(std::move(conditions_)),
        feature(std::move(feature_)),
        slot(std::move(slot_)),
        effects(std::move(effects_)),
        order(std::move(order_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &data::source>,
                           urd::field<"target", &data::target>,
                           urd::field<"conditions", &data::conditions>,
                           urd::field<"feature", &data::feature>,
                           urd::field<"slot", &data::slot>,
                           urd::field<"effects", &data::effects>,
                           urd::field<"order", &data::order>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::Rule<Kind>> key() const noexcept { return urd::key<runir::kr::policy::Rule<Kind>>(index); }
};

template<>
struct data<runir::kr::policy::Rule<runir::kr::policy::PolicyTag>>
{
    urd::key<runir::kr::policy::Rule<runir::kr::policy::PolicyTag>> index;
    urd::index<runir::kr::policy::MemoryState> source;
    urd::index<runir::kr::policy::MemoryState> target;
    runir::kr::policy::ConditionList conditions;
    runir::kr::policy::EffectList effects;

    data() = default;

    data(urd::index<runir::kr::policy::MemoryState> source_,
         urd::index<runir::kr::policy::MemoryState> target_,
         runir::kr::policy::ConditionList conditions_,
         runir::kr::policy::EffectList effects_) :
        index(),
        source(source_),
        target(target_),
        conditions(std::move(conditions_)),
        effects(std::move(effects_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &data::source>,
                           urd::field<"target", &data::target>,
                           urd::field<"conditions", &data::conditions>,
                           urd::field<"effects", &data::effects>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::Rule<runir::kr::policy::PolicyTag>> key() const noexcept
    { return urd::key<runir::kr::policy::Rule<runir::kr::policy::PolicyTag>>(index); }
};

template<>
struct data<runir::kr::policy::Rule<runir::kr::policy::ControlTag>>
{
    urd::key<runir::kr::policy::Rule<runir::kr::policy::ControlTag>> index;
    urd::index<runir::kr::policy::MemoryState> source;
    urd::index<runir::kr::policy::MemoryState> target;
    runir::kr::policy::ConditionList conditions;

    data() = default;

    data(urd::index<runir::kr::policy::MemoryState> source_,
         urd::index<runir::kr::policy::MemoryState> target_,
         runir::kr::policy::ConditionList conditions_) :
        index(),
        source(source_),
        target(target_),
        conditions(std::move(conditions_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &data::source>, urd::field<"target", &data::target>, urd::field<"conditions", &data::conditions>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::Rule<runir::kr::policy::ControlTag>> key() const noexcept
    { return urd::key<runir::kr::policy::Rule<runir::kr::policy::ControlTag>>(index); }
};

template<>
struct data<runir::kr::policy::Rule<runir::kr::policy::DoTag>>
{
    urd::key<runir::kr::policy::Rule<runir::kr::policy::DoTag>> index;
    urd::index<runir::kr::policy::MemoryState> source;
    urd::index<runir::kr::policy::MemoryState> target;
    runir::kr::policy::ConditionList conditions;
    runir::kr::policy::EffectList effects;
    urd::flat_string action_name;
    urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::dl::ConceptTag>>>, urd::flat> arguments;

    data() = default;

    data(urd::index<runir::kr::policy::MemoryState> source_,
         urd::index<runir::kr::policy::MemoryState> target_,
         runir::kr::policy::ConditionList conditions_,
         runir::kr::policy::EffectList effects_,
         urd::flat_string action_name_,
         urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::dl::ConceptTag>>>, urd::flat> arguments_) :
        index(),
        source(source_),
        target(target_),
        conditions(std::move(conditions_)),
        effects(std::move(effects_)),
        action_name(std::move(action_name_)),
        arguments(std::move(arguments_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &data::source>,
                           urd::field<"target", &data::target>,
                           urd::field<"conditions", &data::conditions>,
                           urd::field<"effects", &data::effects>,
                           urd::field<"action_name", &data::action_name>,
                           urd::field<"arguments", &data::arguments>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::Rule<runir::kr::policy::DoTag>> key() const noexcept
    { return urd::key<runir::kr::policy::Rule<runir::kr::policy::DoTag>>(index); }
};

template<>
struct data<runir::kr::policy::Rule<runir::kr::policy::ActionTag>>
{
    urd::key<runir::kr::policy::Rule<runir::kr::policy::ActionTag>> index;
    urd::index<runir::kr::policy::MemoryState> source;
    urd::index<runir::kr::policy::MemoryState> target;
    runir::kr::policy::ConditionList conditions;
    runir::kr::policy::EffectList effects;
    urd::flat_string action_name;
    urd::index<runir::kr::features::Feature<runir::kr::features::QueryFeature>> query_feature;

    data() = default;

    data(urd::index<runir::kr::policy::MemoryState> source_,
         urd::index<runir::kr::policy::MemoryState> target_,
         runir::kr::policy::ConditionList conditions_,
         runir::kr::policy::EffectList effects_,
         urd::flat_string action_name_,
         urd::index<runir::kr::features::Feature<runir::kr::features::QueryFeature>> query_feature_) :
        index(),
        source(source_),
        target(target_),
        conditions(std::move(conditions_)),
        effects(std::move(effects_)),
        action_name(std::move(action_name_)),
        query_feature(query_feature_)
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &data::source>,
                           urd::field<"target", &data::target>,
                           urd::field<"conditions", &data::conditions>,
                           urd::field<"effects", &data::effects>,
                           urd::field<"action_name", &data::action_name>,
                           urd::field<"query_feature", &data::query_feature>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::Rule<runir::kr::policy::ActionTag>> key() const noexcept
    { return urd::key<runir::kr::policy::Rule<runir::kr::policy::ActionTag>>(index); }
};

template<>
struct data<runir::kr::policy::Rule<runir::kr::policy::CallTag>>
{
    urd::key<runir::kr::policy::Rule<runir::kr::policy::CallTag>> index;
    urd::index<runir::kr::policy::MemoryState> source;
    urd::index<runir::kr::policy::MemoryState> target;
    runir::kr::policy::ConditionList conditions;
    urd::index<runir::kr::policy::ModuleSymbol> callee;
    urd::Store<urd::sequence<runir::kr::policy::CallArgument>, urd::flat> arguments;
    runir::kr::policy::EffectList effects;

    data() = default;

    data(urd::index<runir::kr::policy::MemoryState> source_,
         urd::index<runir::kr::policy::MemoryState> target_,
         runir::kr::policy::ConditionList conditions_,
         urd::index<runir::kr::policy::ModuleSymbol> callee_,
         urd::Store<urd::sequence<runir::kr::policy::CallArgument>, urd::flat> arguments_,
         runir::kr::policy::EffectList effects_) :
        index(),
        source(source_),
        target(target_),
        conditions(std::move(conditions_)),
        callee(callee_),
        arguments(std::move(arguments_)),
        effects(std::move(effects_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &data::source>,
                           urd::field<"target", &data::target>,
                           urd::field<"conditions", &data::conditions>,
                           urd::field<"callee", &data::callee>,
                           urd::field<"arguments", &data::arguments>,
                           urd::field<"effects", &data::effects>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::Rule<runir::kr::policy::CallTag>> key() const noexcept
    { return urd::key<runir::kr::policy::Rule<runir::kr::policy::CallTag>>(index); }
};

template<>
struct data<runir::kr::policy::Rule<runir::kr::policy::BacktrackTag>>
{
    urd::key<runir::kr::policy::Rule<runir::kr::policy::BacktrackTag>> index;
    urd::index<runir::kr::policy::MemoryState> source;
    runir::kr::policy::ConditionList conditions;

    data() = default;

    data(urd::index<runir::kr::policy::MemoryState> source_, runir::kr::policy::ConditionList conditions_) :
        index(),
        source(source_),
        conditions(std::move(conditions_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"source", &data::source>, urd::field<"conditions", &data::conditions>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::Rule<runir::kr::policy::BacktrackTag>> key() const noexcept
    { return urd::key<runir::kr::policy::Rule<runir::kr::policy::BacktrackTag>>(index); }
};

template<>
struct data<runir::kr::policy::Rule<runir::kr::policy::CruleTag>>
{
    urd::key<runir::kr::policy::Rule<runir::kr::policy::CruleTag>> index;
    urd::index<runir::kr::policy::MemoryState> source;
    urd::index<runir::kr::policy::MemoryState> target;
    runir::kr::policy::ConditionList conditions;
    runir::kr::policy::EffectList effects;
    urd::flat_string action_name;
    urd::Store<urd::sequence<urd::flat_string>, urd::flat> argument_names;
    urd::Store<urd::sequence<urd::index<runir::kr::policy::XCondition>>, urd::flat> xconditions;
    urd::Store<urd::sequence<urd::index<runir::kr::policy::XEffect>>, urd::flat> xeffects;

    data() = default;

    data(urd::index<runir::kr::policy::MemoryState> source_,
         urd::index<runir::kr::policy::MemoryState> target_,
         runir::kr::policy::ConditionList conditions_,
         runir::kr::policy::EffectList effects_,
         urd::flat_string action_name_,
         urd::Store<urd::sequence<urd::flat_string>, urd::flat> argument_names_,
         urd::Store<urd::sequence<urd::index<runir::kr::policy::XCondition>>, urd::flat> xconditions_,
         urd::Store<urd::sequence<urd::index<runir::kr::policy::XEffect>>, urd::flat> xeffects_) :
        index(),
        source(source_),
        target(target_),
        conditions(std::move(conditions_)),
        effects(std::move(effects_)),
        action_name(std::move(action_name_)),
        argument_names(std::move(argument_names_)),
        xconditions(std::move(xconditions_)),
        xeffects(std::move(xeffects_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"source", &data::source>,
                           urd::field<"target", &data::target>,
                           urd::field<"conditions", &data::conditions>,
                           urd::field<"effects", &data::effects>,
                           urd::field<"action_name", &data::action_name>,
                           urd::field<"argument_names", &data::argument_names>,
                           urd::field<"xconditions", &data::xconditions>,
                           urd::field<"xeffects", &data::xeffects>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::Rule<runir::kr::policy::CruleTag>> key() const noexcept
    { return urd::key<runir::kr::policy::Rule<runir::kr::policy::CruleTag>>(index); }
};

}  // namespace urd

#endif
