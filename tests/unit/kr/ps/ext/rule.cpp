// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/ps/ext/declarations.hpp"

#include <concepts>
#include <runir/kr/ps/ext/repository.hpp>
#include <runir/kr/ps/ext/rule_data.hpp>
#include <runir/kr/ps/ext/rule_view.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::ps_ext_rule
{

namespace
{

template<kr::ps::ext::RuleKind Kind>
using Entity = kr::ps::ext::Rule<Kind>;

template<kr::ps::ext::RuleKind Kind>
using View = urd::index_view<Entity<Kind>, kr::ps::ext::Repository>;

template<typename Kind>
concept RuleContract = kr::ps::ext::RuleKind<Kind> && std::constructible_from<urd::index<Entity<Kind>>, ygg::uint_t>
                       && std::totally_ordered<urd::index<Entity<Kind>>> && std::totally_ordered<urd::data<Entity<Kind>>> && std::totally_ordered<View<Kind>>
                       && std::same_as<View<Kind>, kr::ps::ext::RuleView<Kind>> && requires(urd::data<Entity<Kind>>& data, const View<Kind>& view) {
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

template<kr::dl::CategoryTag Category>
using Load = kr::ps::ext::LoadTag<Category>;

template<typename Kind>
concept BindingRuleContract =
    kr::ps::ext::BindingRuleKind<Kind> && TransitionRuleContract<Kind> && requires(urd::data<Entity<Kind>>& data, const View<Kind>& view) {
        data.feature;
        data.slot;
        data.effects;
        view.feature();
        view.slot();
        view.effects();
    };

using Sketch = kr::ps::ext::SketchTag;
using Do = kr::ps::ext::DoTag;
using Action = kr::ps::ext::ActionTag;
using Call = kr::ps::ext::CallTag;
using Backtrack = kr::ps::ext::BacktrackTag;

static_assert(RuleContract<Backtrack>);
static_assert(!TransitionRuleContract<Backtrack>);
static_assert(!HasEffects<Backtrack>);

static_assert(BindingRuleContract<Load<kr::dl::ConceptTag>>);
static_assert(BindingRuleContract<Load<kr::dl::RoleTag>>);
static_assert(BindingRuleContract<kr::ps::ext::ChooseTag<kr::dl::ConceptTag>>);
static_assert(BindingRuleContract<kr::ps::ext::ChooseTag<kr::dl::RoleTag>>);
static_assert(kr::ps::ext::ChooseRuleView<View<kr::ps::ext::ChooseTag<kr::dl::ConceptTag>>>);
static_assert(!kr::ps::ext::LoadRuleView<View<kr::ps::ext::ChooseTag<kr::dl::RoleTag>>>);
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
    data.query_feature;
    view.effects();
    view.action_name();
    view.query_feature();
});
static_assert(TransitionRuleContract<Call> && requires(urd::data<Entity<Call>>& data, const View<Call>& view) {
    data.callee;
    data.arguments;
    view.callee();
    view.arguments();
});

}  // namespace

}
