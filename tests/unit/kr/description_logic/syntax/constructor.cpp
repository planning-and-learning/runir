// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/features/syntax/repository.hpp"

#include <concepts>
#include <gtest/gtest.h>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <tyr/formalism/repository.hpp>
#include <utility>

namespace runir::tests::description_logic_constructor
{

namespace
{

template<typename T, typename Repository>
concept IndexedDataView = std::constructible_from<urd::index<T>, ygg::uint_t> && urd::Identifiable<urd::index<T>> && urd::Identifiable<urd::data<T>>
                          && urd::Identifiable<urd::index_view<T, Repository>> && std::totally_ordered<urd::index<T>> && std::totally_ordered<urd::data<T>>
                          && std::totally_ordered<urd::index_view<T, Repository>> && requires(urd::data<T>& data, const urd::index_view<T, Repository>& view) {
                                 data.index;
                                 data.variant;
                                 view.index();
                                 view.variant();
                             };

template<typename... Ts>
consteval bool indexed_data_views(boost::mp11::mp_list<Ts...>)
{ return (IndexedDataView<Ts, kr::description_logic::Repository> && ...); }

template<typename Category>
consteval bool view_alias()
{
    using Entity = kr::description_logic::Constructor<Category>;
    using View = urd::index_view<Entity, kr::description_logic::Repository>;
    static_assert(std::same_as<View, kr::description_logic::ConstructorView<Category>>);
    if constexpr (false)
        return std::same_as<View, kr::description_logic::ConstructorView<Category>>;
    else if constexpr (true)
        return std::same_as<View, kr::description_logic::ConstructorView<Category>>;
    else
        return std::same_as<View, kr::description_logic::ConstructorView<Category>>;
}

template<typename... Categories>
consteval bool view_aliases(boost::mp11::mp_list<Categories...>)
{ return (view_alias<Categories>() && ...); }

static_assert(indexed_data_views<>(kr::description_logic::ConstructorTypes {}));
static_assert(view_aliases<>(kr::description_logic::CategoryTags {}));

}  // namespace

TEST(RunirKrDescriptionLogicConstructor, PreservesConcreteVariant)
{
    using Concrete = kr::description_logic::Concept<kr::description_logic::SemanticFamily, kr::description_logic::TopTag>;
    using Constructor = kr::description_logic::Constructor<kr::description_logic::ConceptTag>;
    auto planning_repository = std::make_shared<tyr::formalism::Repository>();
    auto repository_features = std::make_shared<kr::features::Repository>(planning_repository);
    auto repository = repository_features->pointer<kr::description_logic::Repository>();
    auto concrete = urd::data<Concrete>();
    const auto concrete_index = repository->insert(concrete).first.index();
    auto data = urd::data<Constructor>(concrete_index, false);
    const auto constructor = repository->insert(data).first;

    ASSERT_TRUE((std::holds_alternative<urd::index_view<Concrete, runir::kr::description_logic::Repository>>(constructor.variant())));
    EXPECT_EQ((std::get<urd::index_view<Concrete, runir::kr::description_logic::Repository>>(constructor.variant()).index()), concrete_index);
}

TEST(RunirKrDescriptionLogicConstructor, SharedInterningCanonicalizesAndPrepares)
{
    const auto check = []()
    {
        auto planning_repository = std::make_shared<tyr::formalism::Repository>();
        auto repository_features = std::make_shared<kr::features::Repository>(planning_repository);
        auto repository = repository_features->pointer<kr::description_logic::Repository>();
        auto top = urd::data<kr::description_logic::Concept<kr::description_logic::SemanticFamily, kr::description_logic::TopTag>>();
        auto bot = urd::data<kr::description_logic::Concept<kr::description_logic::SemanticFamily, kr::description_logic::BotTag>>();
        auto first_data = urd::data<kr::description_logic::Constructor<kr::description_logic::ConceptTag>>(repository->insert(top).first.index(), false);
        auto second_data = urd::data<kr::description_logic::Constructor<kr::description_logic::ConceptTag>>(repository->insert(bot).first.index(), false);
        const auto first = repository->insert(first_data).first;
        const auto second = repository->insert(second_data).first;
        EXPECT_TRUE(first.is_static());
        EXPECT_TRUE(second.is_static());

        auto data = urd::data<kr::description_logic::Concept<kr::description_logic::SemanticFamily, kr::description_logic::IntersectionTag>>(second.index(),
                                                                                                                                             first.index());
        ASSERT_FALSE(kr::description_logic::is_canonical(data));
        const auto [intersection, created] = repository->insert(data);
        EXPECT_TRUE(created);
        EXPECT_TRUE(kr::description_logic::is_canonical(data));
        EXPECT_EQ(data.left_operand, first.index());
        std::swap(data.left_operand, data.right_operand);
        const auto [same, duplicate_created] = repository->insert(data);
        EXPECT_FALSE(duplicate_created);
        EXPECT_EQ(same.index(), intersection.index());
    };
    check();
}

}
