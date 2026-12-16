// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <runir/kr/policy/syntax/effect_data.hpp>
#include <runir/kr/policy/syntax/effect_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::policy_description_logic_effect
{

namespace
{

template<typename Entity>
using View = urd::index_view<Entity, kr::policy::Repository>;

template<typename Entity>
concept IndexedDataView = std::constructible_from<urd::index<Entity>, ygg::uint_t> && std::totally_ordered<urd::index<Entity>>
                          && std::totally_ordered<urd::data<Entity>> && std::totally_ordered<View<Entity>>;

template<typename Entity>
concept EffectContract = IndexedDataView<Entity> && requires(urd::data<Entity>& data, const View<Entity>& view) {
    data.index;
    data.feature;
    view.index();
    view.feature();
};

template<typename Feature, typename Observation>
using Effect = kr::policy::ConcreteEffect<Feature, Observation>;

using ConcreteTypes = boost::mp11::mp_list<Effect<kr::description_logic::BooleanTag, kr::policy::Positive>,
                                           Effect<kr::description_logic::BooleanTag, kr::policy::Negative>,
                                           Effect<kr::description_logic::BooleanTag, kr::policy::Unchanged>,
                                           Effect<kr::description_logic::NumericalTag, kr::policy::Increases>,
                                           Effect<kr::description_logic::NumericalTag, kr::policy::Decreases>,
                                           Effect<kr::description_logic::NumericalTag, kr::policy::Unchanged>>;
static_assert(std::same_as<kr::policy::EffectVariant, urd::index_variant<ConcreteTypes>>);
static_assert(std::same_as<kr::policy::EffectTypes, ConcreteTypes>);

static_assert(EffectContract<Effect<kr::description_logic::BooleanTag, kr::policy::Positive>>);
static_assert(EffectContract<Effect<kr::description_logic::BooleanTag, kr::policy::Negative>>);
static_assert(EffectContract<Effect<kr::description_logic::BooleanTag, kr::policy::Unchanged>>);
static_assert(EffectContract<Effect<kr::description_logic::NumericalTag, kr::policy::Increases>>);
static_assert(EffectContract<Effect<kr::description_logic::NumericalTag, kr::policy::Decreases>>);
static_assert(EffectContract<Effect<kr::description_logic::NumericalTag, kr::policy::Unchanged>>);

}  // namespace

}
