// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/declarations.hpp"

#include <cista/reflection/to_tuple.h>
#include <concepts>
#include <runir/kr/description_logic/outputs/syntax/feature_data.hpp>
#include <runir/kr/description_logic/outputs/syntax/feature_view.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <boost/mp11/list.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::features_description_logic_feature
{

namespace
{

template<typename Entity>
using View = urd::index_view<Entity, kr::description_logic::Repository>;

/// A concrete feature's expression: an index of one of its category's DL kinds.
template<typename... Expressions>
using Expression = urd::index_variant<boost::mp11::mp_list<Expressions...>>;

template<typename Entity, typename... Expressions>
concept ConcreteFeatureContract =
    std::constructible_from<urd::index<Entity>, ygg::uint_t> && std::totally_ordered<urd::index<Entity>> && std::totally_ordered<urd::data<Entity>>
    && std::totally_ordered<View<Entity>> && std::constructible_from<urd::data<Entity>, Expression<Expressions...>>
    && requires(urd::data<Entity>& data, const View<Entity>& view) {
           data.index;
           data.expression;
           { data.expression } -> std::same_as<Expression<Expressions...>&>;
           { ::cista::to_tuple(std::as_const(data)) } -> std::same_as<std::tuple<const urd::index<Entity>&, const Expression<Expressions...>&>>;
           requires std::same_as<std::remove_cvref_t<std::tuple_element_t<0, urd::identity_t<urd::data<Entity>>>>, Expression<Expressions...>>;
           view.index();
           view.expression();
       };

template<typename Feature>
using ConcreteFeature = kr::description_logic::outputs::ConcreteFeature<Feature>;

// A relation feature's expression is a concept or a role.
static_assert(ConcreteFeatureContract<ConcreteFeature<kr::features::RelationTag>,
                                      kr::description_logic::Constructor<kr::description_logic::ConceptTag>,
                                      kr::description_logic::Constructor<kr::description_logic::RoleTag>>);

}  // namespace

}
