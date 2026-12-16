// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <runir/kr/policy/syntax/condition_data.hpp>
#include <runir/kr/policy/syntax/condition_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::policy_description_logic_condition
{

namespace
{

template<typename Entity>
using View = urd::index_view<Entity, kr::policy::Repository>;

template<typename Entity>
concept IndexedDataView = std::constructible_from<urd::index<Entity>, ygg::uint_t> && std::totally_ordered<urd::index<Entity>>
                          && std::totally_ordered<urd::data<Entity>> && std::totally_ordered<View<Entity>>;

template<typename Entity>
concept ConditionContract = IndexedDataView<Entity> && requires(urd::data<Entity>& data, const View<Entity>& view) {
    data.index;
    data.feature;
    view.index();
    view.feature();
};

template<typename Feature, typename Observation>
using Condition = kr::policy::ConcreteCondition<Feature, Observation>;

using ConcreteTypes = boost::mp11::mp_list<Condition<kr::description_logic::BooleanTag, kr::policy::Positive>,
                                           Condition<kr::description_logic::BooleanTag, kr::policy::Negative>,
                                           Condition<kr::description_logic::NumericalTag, kr::policy::EqualZero>,
                                           Condition<kr::description_logic::NumericalTag, kr::policy::GreaterZero>>;
static_assert(std::same_as<kr::policy::ConditionVariant, urd::index_variant<ConcreteTypes>>);
static_assert(std::same_as<kr::policy::ConditionTypes, ConcreteTypes>);

static_assert(ConditionContract<Condition<kr::description_logic::BooleanTag, kr::policy::Positive>>);
static_assert(ConditionContract<Condition<kr::description_logic::BooleanTag, kr::policy::Negative>>);
static_assert(ConditionContract<Condition<kr::description_logic::NumericalTag, kr::policy::EqualZero>>);
static_assert(ConditionContract<Condition<kr::description_logic::NumericalTag, kr::policy::GreaterZero>>);

}  // namespace

}
