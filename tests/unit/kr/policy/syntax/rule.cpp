// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/declarations.hpp"

#include <concepts>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/policy/syntax/rule_data.hpp>
#include <runir/kr/policy/syntax/rule_view.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::policy_rule
{

namespace
{

template<kr::policy::RuleKind Kind>
using Entity = kr::policy::Rule<Kind>;

template<kr::policy::RuleKind Kind>
using View = urd::index_view<Entity<Kind>, kr::policy::Repository>;

template<typename Kind>
concept RuleContract = kr::policy::RuleKind<Kind> && std::constructible_from<urd::index<Entity<Kind>>, ygg::uint_t>
                       && std::totally_ordered<urd::index<Entity<Kind>>> && std::totally_ordered<urd::data<Entity<Kind>>> && std::totally_ordered<View<Kind>>
                       && std::same_as<View<Kind>, kr::policy::RuleView<Kind>> && requires(urd::data<Entity<Kind>>& data, const View<Kind>& view) {
                              data.index;
                              data.source;
                              data.conditions;
                              view.index();
                              view.source();
                              view.conditions();
                          };

template<typename Kind>
concept TransitionRuleContract = RuleContract<Kind> && requires(urd::data<Entity<Kind>>& data, const View<Kind>& view) {
    data.target;
    view.target();
};

template<typename Kind>
concept HasEffects = requires(urd::data<Entity<Kind>>& data, const View<Kind>& view) {
    data.effects;
    view.effects();
};

template<kr::description_logic::ValueCategoryTag Category>
using Load = kr::policy::LoadTag<Category>;

template<typename Kind>
concept BindingRuleContract =
    kr::policy::BindingRuleKind<Kind> && TransitionRuleContract<Kind> && requires(urd::data<Entity<Kind>>& data, const View<Kind>& view) {
        data.feature;
        data.slot;
        data.effects;
        view.feature();
        view.slot();
        view.effects();
    };

using Sketch = kr::policy::PolicyTag;
using Do = kr::policy::DoTag;
using Action = kr::policy::ActionTag;
using Call = kr::policy::CallTag;
using Backtrack = kr::policy::BacktrackTag;

static_assert(RuleContract<Backtrack>);
static_assert(!TransitionRuleContract<Backtrack>);
static_assert(!HasEffects<Backtrack>);

static_assert(BindingRuleContract<Load<kr::description_logic::ConceptTag>>);
static_assert(BindingRuleContract<Load<kr::description_logic::RoleTag>>);
static_assert(BindingRuleContract<kr::policy::ChooseTag<kr::description_logic::ConceptTag>>);
static_assert(BindingRuleContract<kr::policy::ChooseTag<kr::description_logic::RoleTag>>);
static_assert(kr::policy::ChooseRuleView<View<kr::policy::ChooseTag<kr::description_logic::ConceptTag>>>);
static_assert(!kr::policy::LoadRuleView<View<kr::policy::ChooseTag<kr::description_logic::RoleTag>>>);
static_assert(TransitionRuleContract<Sketch> && requires(urd::data<Entity<Sketch>>& data, const View<Sketch>& view) {
    data.effects;
    view.effects();
});
static_assert(TransitionRuleContract<Do> && requires(urd::data<Entity<Do>>& data, const View<Do>& view) {
    data.effects;
    data.action_name;
    data.arguments;
    view.effects();
    view.action_name();
    view.arguments();
});
static_assert(TransitionRuleContract<Action> && requires(urd::data<Entity<Action>>& data, const View<Action>& view) {
    data.effects;
    data.action_name;
    data.feature;
    view.effects();
    view.action_name();
    view.feature();
});
static_assert(TransitionRuleContract<Call> && requires(urd::data<Entity<Call>>& data, const View<Call>& view) {
    data.callee;
    data.arguments;
    data.effects;
    view.callee();
    view.arguments();
    view.effects();
});

}  // namespace

}
