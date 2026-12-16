// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/declarations.hpp"

#include <cista/reflection/to_tuple.h>
#include <concepts>
#include <runir/kr/features/syntax/repository.hpp>
#include <runir/kr/features/syntax/feature_data.hpp>
#include <runir/kr/features/syntax/feature_view.hpp>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::features_feature
{

namespace
{

template<typename Entity>
using View = urd::index_view<Entity, kr::features::Repository>;

template<typename Entity, typename... Concretes>
concept FeatureContract =
    std::constructible_from<urd::index<Entity>, ygg::uint_t> && std::totally_ordered<urd::index<Entity>> && std::totally_ordered<urd::data<Entity>>
    && std::totally_ordered<View<Entity>> && std::same_as<decltype(urd::data<Entity>::variant), urd::flat_variant<urd::index<Concretes>...>>
    && requires(urd::data<Entity>& data, const View<Entity>& view) {
           data.index;
           data.variant;
           data.symbol;
           {
               ::cista::to_tuple(std::as_const(data))
           } -> std::same_as<std::tuple<const urd::index<Entity>&, const decltype(urd::data<Entity>::variant)&, const urd::flat_string&>>;
           requires std::same_as<std::remove_cvref_t<std::tuple_element_t<0, urd::identity_t<urd::data<Entity>>>>, decltype(urd::data<Entity>::variant)>;
           requires std::same_as<std::remove_cvref_t<std::tuple_element_t<1, urd::identity_t<urd::data<Entity>>>>, urd::flat_string>;
           view.index();
           view.variant();
           view.symbol();
       };

using RelationFeature = kr::features::Feature<kr::features::RelationTag>;
using BooleanFeature = kr::features::Feature<kr::description_logic::BooleanTag>;
using NumericalFeature = kr::features::Feature<kr::description_logic::NumericalTag>;

template<typename FeatureTag>
using ConcreteFeature = kr::description_logic::adaptors::ConcreteFeature<FeatureTag>;

template<typename FeatureTag>
using IndexicalFeature = kr::indexicals::adaptors::ConcreteFeature<FeatureTag>;

template<typename FeatureTag>
using DatalogFeature = kr::datalog::adaptors::ConcreteFeature<FeatureTag>;

template<typename FeatureTag>
using MeasureFeature = kr::measures::adaptors::ConcreteFeature<FeatureTag>;

template<typename FeatureTag>
using RelationalFeature = kr::relational::adaptors::ConcreteFeature<FeatureTag>;

template<typename FeatureTag>
using ArithmeticFeature = kr::arithmetic::adaptors::ConcreteFeature<FeatureTag>;

template<typename FeatureTag>
using PropositionalFeature = kr::propositional::adaptors::ConcreteFeature<FeatureTag>;

// A feature of each category is a concrete feature of each language producing it, in FeatureLanguages order: a relation
// one an indexical, a DL, a relational or a Datalog feature; a Boolean one an indexical, a Datalog, a measure
// (b_nonempty), an arithmetic (a comparison) or a propositional feature; a numerical one an indexical, a relational
// (n_value), a Datalog, a measure (n_count) or an arithmetic feature.
static_assert(FeatureContract<RelationFeature,
                              IndexicalFeature<kr::features::RelationTag>,
                              ConcreteFeature<kr::features::RelationTag>,
                              RelationalFeature<kr::features::RelationTag>,
                              DatalogFeature<kr::features::RelationTag>>);
static_assert(FeatureContract<BooleanFeature,
                              IndexicalFeature<kr::description_logic::BooleanTag>,
                              DatalogFeature<kr::description_logic::BooleanTag>,
                              MeasureFeature<kr::description_logic::BooleanTag>,
                              ArithmeticFeature<kr::description_logic::BooleanTag>,
                              PropositionalFeature<kr::description_logic::BooleanTag>>);
static_assert(FeatureContract<NumericalFeature,
                              IndexicalFeature<kr::description_logic::NumericalTag>,
                              RelationalFeature<kr::description_logic::NumericalTag>,
                              DatalogFeature<kr::description_logic::NumericalTag>,
                              MeasureFeature<kr::description_logic::NumericalTag>,
                              ArithmeticFeature<kr::description_logic::NumericalTag>>);
static_assert(std::same_as<View<RelationFeature>, kr::policy::RelationFeatureView>);
static_assert(std::same_as<View<BooleanFeature>, kr::policy::BooleanFeatureView>);
static_assert(std::same_as<View<NumericalFeature>, kr::policy::NumericalFeatureView>);

}  // namespace

}
