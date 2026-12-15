// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/declarations.hpp"

#include <cista/reflection/to_tuple.h>
#include <concepts>
#include <runir/kr/features/dl/syntax/feature_data.hpp>
#include <runir/kr/features/dl/syntax/feature_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::features_dl_feature
{

namespace
{

template<typename Entity>
using View = urd::index_view<Entity, kr::policy::Repository>;

template<typename Entity, typename Expression>
concept ConcreteFeatureContract =
    std::constructible_from<urd::index<Entity>, ygg::uint_t> && std::totally_ordered<urd::index<Entity>> && std::totally_ordered<urd::data<Entity>>
    && std::totally_ordered<View<Entity>> && std::constructible_from<urd::data<Entity>, urd::index<Expression>, urd::flat_string>
    && std::constructible_from<urd::data<Entity>, urd::index<Expression>, const std::string&> && requires(urd::data<Entity>& data, const View<Entity>& view) {
           data.index;
           data.feature;
           data.symbol;
           { data.feature } -> std::same_as<urd::index<Expression>&>;
           {
               ::cista::to_tuple(std::as_const(data))
           } -> std::same_as<std::tuple<const urd::index<Entity>&, const urd::index<Expression>&, const urd::flat_string&>>;
           requires std::same_as<std::remove_cvref_t<std::tuple_element_t<0, urd::identity_t<urd::data<Entity>>>>, urd::index<Expression>>;
           requires std::same_as<std::remove_cvref_t<std::tuple_element_t<1, urd::identity_t<urd::data<Entity>>>>, urd::flat_string>;
           view.index();
           view.feature();
           view.symbol();
       };

template<typename Feature>
using ConcreteFeature = kr::features::dl::ConcreteFeature<Feature>;

static_assert(ConcreteFeatureContract<ConcreteFeature<kr::dl::ConceptTag>, kr::dl::Constructor<kr::dl::ConceptTag>>);
static_assert(ConcreteFeatureContract<ConcreteFeature<kr::dl::RoleTag>, kr::dl::Constructor<kr::dl::RoleTag>>);
static_assert(ConcreteFeatureContract<ConcreteFeature<kr::dl::BooleanTag>, kr::dl::Constructor<kr::dl::BooleanTag>>);
static_assert(ConcreteFeatureContract<ConcreteFeature<kr::dl::NumericalTag>, kr::dl::Constructor<kr::dl::NumericalTag>>);

static_assert(ConcreteFeatureContract<ConcreteFeature<kr::features::QueryFeature>, kr::dl::Query<>>);

}  // namespace

}
