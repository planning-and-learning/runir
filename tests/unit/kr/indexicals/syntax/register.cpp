// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include <concepts>
#include <gtest/gtest.h>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <tyr/formalism/repository.hpp>

namespace runir::tests::indexicals_register
{

namespace
{

template<typename T, typename Repository>
concept IndexedDataView = std::constructible_from<urd::index<T>, ygg::uint_t> && urd::Identifiable<urd::index<T>> && urd::Identifiable<urd::data<T>>
                          && urd::Identifiable<urd::index_view<T, Repository>> && std::totally_ordered<urd::index<T>> && std::totally_ordered<urd::data<T>>
                          && std::totally_ordered<urd::index_view<T, Repository>> && requires(urd::data<T>& data, const urd::index_view<T, Repository>& view) {
                                 data.index;
                                 data.name;
                                 data.identifier;
                                 view.index();
                                 view.name();
                                 view.identifier();
                             };

template<typename Repository, typename... Ts>
consteval bool indexed_data_views(boost::mp11::mp_list<Ts...>)
{ return (IndexedDataView<Ts, Repository> && ...); }

using RegisterTypes = boost::mp11::mp_list<kr::indexicals::Register<kr::description_logic::ConceptTag>, kr::indexicals::Register<kr::description_logic::RoleTag>>;
using RegisterIdentifierTypes = boost::mp11::mp_list<kr::description_logic::RegisterIdentifier<kr::description_logic::ConceptTag>, kr::description_logic::RegisterIdentifier<kr::description_logic::RoleTag>>;

template<typename... Ts>
consteval bool identifiers(boost::mp11::mp_list<Ts...>)
{ return ((std::constructible_from<Ts, ygg::uint_t> && urd::Identifiable<Ts> && std::totally_ordered<Ts>) && ...); }

static_assert(indexed_data_views<kr::policy::Repository>(RegisterTypes {}));
static_assert(identifiers(RegisterIdentifierTypes {}));

}  // namespace

TEST(RunirKrIndexicalsRegister, ExposesNameAndUnboundedIdentifier)
{
    auto planning_repository = std::make_shared<tyr::formalism::Repository>();
    auto repository = std::make_shared<kr::policy::Repository>(planning_repository);
    auto data = urd::data<kr::indexicals::Register<kr::description_logic::RoleTag>>(std::string("target"), kr::description_logic::RegisterIdentifier<kr::description_logic::RoleTag>(1024));
    const auto reg = repository->insert(data).first;

    EXPECT_EQ(reg.name(), "target");
    EXPECT_EQ(reg.identifier(), kr::description_logic::RegisterIdentifier<kr::description_logic::RoleTag>(1024));
}
}
