// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/ps/declarations.hpp"

#include <cista/reflection/to_tuple.h>
#include <concepts>
#include <runir/kr/ps/base/repository.hpp>
#include <runir/kr/ps/dl/feature_data.hpp>
#include <runir/kr/ps/dl/feature_view.hpp>
#include <urd/elements/flat.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::ps_base_dl_feature
{

namespace
{

template<typename Entity>
using View = urd::index_view<Entity, kr::ps::base::Repository>;

template<typename Entity>
concept IndexedDataView = std::constructible_from<urd::index<Entity>, ygg::uint_t> && std::totally_ordered<urd::index<Entity>>
                          && std::totally_ordered<urd::data<Entity>> && std::totally_ordered<View<Entity>>;

template<typename Entity, typename Concrete>
concept FeatureContract = IndexedDataView<Entity> && std::same_as<decltype(urd::data<Entity>::variant), urd::flat_variant<urd::index<Concrete>>>
                          && requires(urd::data<Entity>& data, const View<Entity>& view) {
                                 data.index;
                                 data.variant;
                                 {
                                     ::cista::to_tuple(std::as_const(data))
                                 } -> std::same_as<std::tuple<const urd::index<Entity>&, const decltype(urd::data<Entity>::variant)&>>;
                                 requires std::same_as<std::remove_cvref_t<std::tuple_element_t<0, urd::detail::identity_t<urd::data<Entity>>>>,
                                                       decltype(urd::data<Entity>::variant)>;
                                 view.index();
                                 view.variant();
                             };

template<typename Entity, typename Expression>
concept ConcreteFeatureContract =
    IndexedDataView<Entity> && std::constructible_from<urd::data<Entity>, urd::index<Expression>, urd::flat_string>
    && std::constructible_from<urd::data<Entity>, urd::index<Expression>, const std::string&> && requires(urd::data<Entity>& data, const View<Entity>& view) {
           data.index;
           data.feature;
           data.symbol;
           { data.feature } -> std::same_as<urd::index<Expression>&>;
           {
               ::cista::to_tuple(std::as_const(data))
           } -> std::same_as<std::tuple<const urd::index<Entity>&, const urd::index<Expression>&, const urd::flat_string&>>;
           requires std::same_as<std::remove_cvref_t<std::tuple_element_t<0, urd::detail::identity_t<urd::data<Entity>>>>, urd::index<Expression>>;
           requires std::same_as<std::remove_cvref_t<std::tuple_element_t<1, urd::detail::identity_t<urd::data<Entity>>>>, urd::flat_string>;
           view.index();
           view.feature();
           view.symbol();
       };

using BooleanFeature = kr::ps::Feature<kr::BaseFamilyTag, kr::dl::BooleanTag>;
using NumericalFeature = kr::ps::Feature<kr::BaseFamilyTag, kr::dl::NumericalTag>;
using ConcreteBooleanFeature = kr::ps::ConcreteFeature<kr::BaseFamilyTag, kr::dl::BooleanTag>;
using ConcreteNumericalFeature = kr::ps::ConcreteFeature<kr::BaseFamilyTag, kr::dl::NumericalTag>;

static_assert(FeatureContract<BooleanFeature, ConcreteBooleanFeature>);
static_assert(FeatureContract<NumericalFeature, ConcreteNumericalFeature>);
static_assert(ConcreteFeatureContract<ConcreteBooleanFeature, kr::dl::Constructor<kr::dl::BooleanTag>>);
static_assert(ConcreteFeatureContract<ConcreteNumericalFeature, kr::dl::Constructor<kr::dl::NumericalTag>>);
static_assert(std::same_as<View<BooleanFeature>, kr::ps::base::dl::BooleanFeatureView>);
static_assert(std::same_as<View<NumericalFeature>, kr::ps::base::dl::NumericalFeatureView>);

}  // namespace

}
