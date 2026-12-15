// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/declarations.hpp"

#include <cista/reflection/to_tuple.h>
#include <concepts>
#include <runir/kr/policy/syntax/repository.hpp>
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
using View = urd::index_view<Entity, kr::policy::Repository>;

template<typename Entity, typename Concrete>
concept FeatureContract =
    std::constructible_from<urd::index<Entity>, ygg::uint_t> && std::totally_ordered<urd::index<Entity>> && std::totally_ordered<urd::data<Entity>>
    && std::totally_ordered<View<Entity>> && std::same_as<decltype(urd::data<Entity>::variant), urd::flat_variant<urd::index<Concrete>>>
    && requires(urd::data<Entity>& data, const View<Entity>& view) {
           data.index;
           data.variant;
           { ::cista::to_tuple(std::as_const(data)) } -> std::same_as<std::tuple<const urd::index<Entity>&, const decltype(urd::data<Entity>::variant)&>>;
           requires std::same_as<std::remove_cvref_t<std::tuple_element_t<0, urd::identity_t<urd::data<Entity>>>>, decltype(urd::data<Entity>::variant)>;
           view.index();
           view.variant();
       };

using ConceptFeature = kr::features::Feature<kr::dl::ConceptTag>;
using RoleFeature = kr::features::Feature<kr::dl::RoleTag>;
using BooleanFeature = kr::features::Feature<kr::dl::BooleanTag>;
using NumericalFeature = kr::features::Feature<kr::dl::NumericalTag>;
using QueryFeature = kr::features::Feature<kr::features::QueryFeature>;

template<typename FeatureTag>
using ConcreteFeature = kr::features::dl::ConcreteFeature<FeatureTag>;

static_assert(FeatureContract<ConceptFeature, ConcreteFeature<kr::dl::ConceptTag>>);
static_assert(FeatureContract<RoleFeature, ConcreteFeature<kr::dl::RoleTag>>);
static_assert(FeatureContract<BooleanFeature, ConcreteFeature<kr::dl::BooleanTag>>);
static_assert(FeatureContract<NumericalFeature, ConcreteFeature<kr::dl::NumericalTag>>);
static_assert(FeatureContract<QueryFeature, ConcreteFeature<kr::features::QueryFeature>>);
static_assert(std::same_as<View<QueryFeature>, kr::policy::QueryFeatureView>);
static_assert(std::same_as<View<BooleanFeature>, kr::policy::BooleanFeatureView>);
static_assert(std::same_as<View<NumericalFeature>, kr::policy::NumericalFeatureView>);

}  // namespace

}
