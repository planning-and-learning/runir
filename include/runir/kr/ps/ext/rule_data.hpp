// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_EXT_RULE_DATA_HPP_
#define RUNIR_KR_PS_EXT_RULE_DATA_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/ps/declarations.hpp"
#include "runir/kr/ps/dl/declarations.hpp"
#include "runir/kr/ps/ext/declarations.hpp"
#include "runir/kr/ps/ext/order_term_data.hpp"

#include <cista/containers/string.h>
#include <cista/containers/variant.h>
#include <cista/containers/vector.h>
#include <string>
#include <tuple>
#include <type_traits>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

template<runir::kr::ps::ext::BindingRuleKind Kind>
    requires std::is_same_v<Kind, runir::kr::ps::ext::LoadTag<runir::kr::ps::ext::RuleCategoryFor<Kind>>>
struct data<runir::kr::ps::ext::Rule<Kind>>
{
    urd::key<runir::kr::ps::ext::Rule<Kind>> index;
    urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> source;
    urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> target;
    runir::kr::ps::ConditionList<runir::kr::ExtFamilyTag> conditions;
    urd::index<runir::kr::ps::Feature<runir::kr::ExtFamilyTag, runir::kr::ps::ext::RuleCategoryFor<Kind>>> feature;
    urd::index<runir::kr::dl::Register<runir::kr::ps::ext::RuleCategoryFor<Kind>>> slot;
    runir::kr::ps::EffectList<runir::kr::ExtFamilyTag> effects;

    data() = default;

    // Registers live in the description-logic repository, hence the separate context parameter.
    data(urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> source_,
         urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> target_,
         runir::kr::ps::ConditionList<runir::kr::ExtFamilyTag> conditions_,
         urd::index<runir::kr::ps::Feature<runir::kr::ExtFamilyTag, runir::kr::ps::ext::RuleCategoryFor<Kind>>> feature_,
         urd::index<runir::kr::dl::Register<runir::kr::ps::ext::RuleCategoryFor<Kind>>> slot_,
         runir::kr::ps::EffectList<runir::kr::ExtFamilyTag> effects_) :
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

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }

    static constexpr auto cista_members() noexcept
    { return urd::Members<&data::index, &data::source, &data::target, &data::conditions, &data::feature, &data::slot, &data::effects> {}; }

    [[nodiscard]] urd::key<runir::kr::ps::ext::Rule<Kind>> key() const noexcept { return urd::key<runir::kr::ps::ext::Rule<Kind>>(index); }
};

template<runir::kr::ps::ext::BindingRuleKind Kind>
    requires std::is_same_v<Kind, runir::kr::ps::ext::ChooseTag<runir::kr::ps::ext::RuleCategoryFor<Kind>>>
struct data<runir::kr::ps::ext::Rule<Kind>>
{
    urd::key<runir::kr::ps::ext::Rule<Kind>> index;
    urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> source;
    urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> target;
    runir::kr::ps::ConditionList<runir::kr::ExtFamilyTag> conditions;
    urd::index<runir::kr::ps::Feature<runir::kr::ExtFamilyTag, runir::kr::ps::ext::RuleCategoryFor<Kind>>> feature;
    urd::index<runir::kr::dl::Register<runir::kr::ps::ext::RuleCategoryFor<Kind>>> slot;
    runir::kr::ps::EffectList<runir::kr::ExtFamilyTag> effects;

    urd::flat_vector<urd::index<runir::kr::ps::ext::OrderTerm>> order;

    data() = default;

    // Registers live in the description-logic repository, hence the separate context parameter.
    data(urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> source_,
         urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> target_,
         runir::kr::ps::ConditionList<runir::kr::ExtFamilyTag> conditions_,
         urd::index<runir::kr::ps::Feature<runir::kr::ExtFamilyTag, runir::kr::ps::ext::RuleCategoryFor<Kind>>> feature_,
         urd::index<runir::kr::dl::Register<runir::kr::ps::ext::RuleCategoryFor<Kind>>> slot_,
         runir::kr::ps::EffectList<runir::kr::ExtFamilyTag> effects_,
         urd::flat_vector<urd::index<runir::kr::ps::ext::OrderTerm>> order_) :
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

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }

    static constexpr auto cista_members() noexcept
    { return urd::Members<&data::index, &data::source, &data::target, &data::conditions, &data::feature, &data::slot, &data::effects, &data::order> {}; }

    [[nodiscard]] urd::key<runir::kr::ps::ext::Rule<Kind>> key() const noexcept { return urd::key<runir::kr::ps::ext::Rule<Kind>>(index); }
};

template<>
struct data<runir::kr::ps::ext::Rule<runir::kr::ps::ext::SketchTag>>
{
    urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::SketchTag>> index;
    urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> source;
    urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> target;
    runir::kr::ps::ConditionList<runir::kr::ExtFamilyTag> conditions;
    runir::kr::ps::EffectList<runir::kr::ExtFamilyTag> effects;

    data() = default;

    data(urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> source_,
         urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> target_,
         runir::kr::ps::ConditionList<runir::kr::ExtFamilyTag> conditions_,
         runir::kr::ps::EffectList<runir::kr::ExtFamilyTag> effects_) :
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

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }

    static constexpr auto cista_members() noexcept { return urd::Members<&data::index, &data::source, &data::target, &data::conditions, &data::effects> {}; }

    [[nodiscard]] urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::SketchTag>> key() const noexcept
    { return urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::SketchTag>>(index); }
};

template<>
struct data<runir::kr::ps::ext::Rule<runir::kr::ps::ext::DoTag>>
{
    urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::DoTag>> index;
    urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> source;
    urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> target;
    runir::kr::ps::ConditionList<runir::kr::ExtFamilyTag> conditions;
    runir::kr::ps::EffectList<runir::kr::ExtFamilyTag> effects;
    urd::flat_string action_name;
    urd::flat_vector<urd::index<runir::kr::ps::Feature<runir::kr::ExtFamilyTag, runir::kr::dl::ConceptTag>>> arguments;

    data() = default;

    data(urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> source_,
         urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> target_,
         runir::kr::ps::ConditionList<runir::kr::ExtFamilyTag> conditions_,
         runir::kr::ps::EffectList<runir::kr::ExtFamilyTag> effects_,
         urd::flat_string action_name_,
         urd::flat_vector<urd::index<runir::kr::ps::Feature<runir::kr::ExtFamilyTag, runir::kr::dl::ConceptTag>>> arguments_) :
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

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }

    static constexpr auto cista_members() noexcept
    { return urd::Members<&data::index, &data::source, &data::target, &data::conditions, &data::effects, &data::action_name, &data::arguments> {}; }

    [[nodiscard]] urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::DoTag>> key() const noexcept
    { return urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::DoTag>>(index); }
};

template<>
struct data<runir::kr::ps::ext::Rule<runir::kr::ps::ext::ActionTag>>
{
    urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::ActionTag>> index;
    urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> source;
    urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> target;
    runir::kr::ps::ConditionList<runir::kr::ExtFamilyTag> conditions;
    runir::kr::ps::EffectList<runir::kr::ExtFamilyTag> effects;
    urd::flat_string action_name;
    urd::index<runir::kr::ps::Feature<runir::kr::ExtFamilyTag, runir::kr::ps::dl::QueryFeature>> query_feature;

    data() = default;

    data(urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> source_,
         urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> target_,
         runir::kr::ps::ConditionList<runir::kr::ExtFamilyTag> conditions_,
         runir::kr::ps::EffectList<runir::kr::ExtFamilyTag> effects_,
         urd::flat_string action_name_,
         urd::index<runir::kr::ps::Feature<runir::kr::ExtFamilyTag, runir::kr::ps::dl::QueryFeature>> query_feature_) :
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

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }

    static constexpr auto cista_members() noexcept
    { return urd::Members<&data::index, &data::source, &data::target, &data::conditions, &data::effects, &data::action_name, &data::query_feature> {}; }

    [[nodiscard]] urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::ActionTag>> key() const noexcept
    { return urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::ActionTag>>(index); }
};

template<>
struct data<runir::kr::ps::ext::Rule<runir::kr::ps::ext::CallTag>>
{
    urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::CallTag>> index;
    urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> source;
    urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> target;
    runir::kr::ps::ConditionList<runir::kr::ExtFamilyTag> conditions;
    urd::index<runir::kr::ps::ModuleSymbol<runir::kr::ExtFamilyTag>> callee;
    urd::flat_vector<runir::kr::ps::ext::CallArgument> arguments;

    data() = default;

    data(urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> source_,
         urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> target_,
         runir::kr::ps::ConditionList<runir::kr::ExtFamilyTag> conditions_,
         urd::index<runir::kr::ps::ModuleSymbol<runir::kr::ExtFamilyTag>> callee_,
         urd::flat_vector<runir::kr::ps::ext::CallArgument> arguments_) :
        index(),
        source(source_),
        target(target_),
        conditions(std::move(conditions_)),
        callee(callee_),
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
                           urd::field<"callee", &data::callee>,
                           urd::field<"arguments", &data::arguments>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }

    static constexpr auto cista_members() noexcept
    { return urd::Members<&data::index, &data::source, &data::target, &data::conditions, &data::callee, &data::arguments> {}; }

    [[nodiscard]] urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::CallTag>> key() const noexcept
    { return urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::CallTag>>(index); }
};

template<>
struct data<runir::kr::ps::ext::Rule<runir::kr::ps::ext::BacktrackTag>>
{
    urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::BacktrackTag>> index;
    urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> source;
    runir::kr::ps::ConditionList<runir::kr::ExtFamilyTag> conditions;

    data() = default;

    data(urd::index<runir::kr::ps::MemoryState<runir::kr::ExtFamilyTag>> source_, runir::kr::ps::ConditionList<runir::kr::ExtFamilyTag> conditions_) :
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

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }

    static constexpr auto cista_members() noexcept { return urd::Members<&data::index, &data::source, &data::conditions> {}; }

    [[nodiscard]] urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::BacktrackTag>> key() const noexcept
    { return urd::key<runir::kr::ps::ext::Rule<runir::kr::ps::ext::BacktrackTag>>(index); }
};

}  // namespace urd

#endif
