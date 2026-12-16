// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include <array>
#include <boost/mp11.hpp>
#include <concepts>
#include <gtest/gtest.h>
#include <runir/kr/description_logic/syntax/cnf_grammar/repository.hpp>
#include <runir/kr/description_logic/syntax/grammar/repository.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include "runir/kr/features/syntax/repository.hpp"
#include <tyr/formalism/repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::description_logic_constructors
{

namespace
{

// The constructor records of the three families: the semantic constructors, grammars and CNF grammars.

using SemanticFamily = kr::description_logic::SemanticFamily;
using GrammarFamily = kr::description_logic::grammar::GrammarFamily;
using CnfGrammarFamily = kr::description_logic::cnf_grammar::CnfGrammarFamily;

template<typename T, typename Repository>
concept IndexedDataView = std::constructible_from<urd::index<T>, ygg::uint_t> && urd::Identifiable<urd::index<T>> && urd::Identifiable<urd::data<T>>
                          && urd::Identifiable<urd::index_view<T, Repository>> && std::totally_ordered<urd::index<T>> && std::totally_ordered<urd::data<T>>
                          && std::totally_ordered<urd::index_view<T, Repository>> && requires(urd::data<T>& data, const urd::index_view<T, Repository>& view) {
                                 data.index;
                                 view.index();
                             };

/// Which members a record holds, in the order of record_view.hpp.
template<typename Data>
constexpr auto members = std::array {
    requires(Data& data) { data.predicate; },     requires(Data& data) { data.polarity; }, requires(Data& data) { data.object; },
    requires(Data& data) { data.objects; },       requires(Data& data) { data.n; },        requires(Data& data) { data.role; },
    requires(Data& data) { data.qualifier; },     requires(Data& data) { data.operand; },  requires(Data& data) { data.left_operand; },
    requires(Data& data) { data.right_operand; }, requires(Data& data) { data.sources; },  requires(Data& data) { data.edges; },
    requires(Data& data) { data.targets; },       requires(Data& data) { data.slot; },     requires(Data& data) { data.argument; },
    requires(Data& data) { data.value; },
};

/// Which accessors a view has, in the order of members.
template<typename View>
constexpr auto accessors = std::array {
    requires(const View& view) { view.predicate(); },     requires(const View& view) { view.polarity(); }, requires(const View& view) { view.object(); },
    requires(const View& view) { view.objects(); },       requires(const View& view) { view.n(); },        requires(const View& view) { view.role(); },
    requires(const View& view) { view.qualifier(); },     requires(const View& view) { view.operand(); },  requires(const View& view) { view.left_operand(); },
    requires(const View& view) { view.right_operand(); }, requires(const View& view) { view.sources(); },  requires(const View& view) { view.edges(); },
    requires(const View& view) { view.targets(); },       requires(const View& view) { view.slot(); },     requires(const View& view) { view.argument(); },
    requires(const View& view) { view.value(); },
};

/// A record and its view through Repository: indexed, and the view has an accessor for each member, and no other.
template<typename Repository, typename... Ts>
consteval bool records_and_views(boost::mp11::mp_list<Ts...>)
{
    return ((
                IndexedDataView<Ts, Repository> && members<urd::data<Ts>> == accessors<urd::index_view<Ts, Repository>>
                && !requires(const urd::index_view<Ts, Repository>& view) { view.columns(); }
                && requires(urd::data<Ts>& data) { data.plan; } == requires(const urd::index_view<Ts, Repository>& view) { view.plan(); })
            && ...);
}

template<typename F, typename Repository>
consteval bool family_records_and_views()
{
    return records_and_views<Repository>(kr::description_logic::RecordTypes<F, kr::description_logic::ConceptTag> {})
           && records_and_views<Repository>(kr::description_logic::RecordTypes<F, kr::description_logic::RoleTag> {});
}

static_assert(family_records_and_views<SemanticFamily, kr::description_logic::Repository>());
static_assert(family_records_and_views<GrammarFamily, kr::description_logic::grammar::Repository>());
static_assert(family_records_and_views<CnfGrammarFamily, kr::description_logic::cnf_grammar::Repository>());

/// The records of the base constructors have the same members in every family; only their operand types differ.
template<template<typename, typename> typename Record, typename... Tags>
consteval bool same_shapes(boost::mp11::mp_list<Tags...>)
{
    return ((members<urd::data<Record<SemanticFamily, Tags>>> == members<urd::data<Record<GrammarFamily, Tags>>>
             && members<urd::data<Record<GrammarFamily, Tags>>> == members<urd::data<Record<CnfGrammarFamily, Tags>>>)
            && ...);
}

static_assert(same_shapes<kr::description_logic::Concept>(kr::description_logic::BaseConceptConstructorTags {}));
static_assert(same_shapes<kr::description_logic::Role>(kr::description_logic::BaseRoleConstructorTags {}));

// Inputs are semantic constructors only.
static_assert(kr::description_logic::ConstructorOf<kr::description_logic::InputTag, SemanticFamily, kr::description_logic::ConceptTag>);
static_assert(!kr::description_logic::ConstructorOf<kr::description_logic::InputTag, GrammarFamily, kr::description_logic::ConceptTag>);
static_assert(!kr::description_logic::ConstructorOf<kr::description_logic::InputTag, CnfGrammarFamily, kr::description_logic::RoleTag>);

// Each tree names its views of the records.
static_assert(
    std::same_as<kr::description_logic::ConceptView<kr::description_logic::TopTag>, urd::index_view<kr::description_logic::Concept<SemanticFamily, kr::description_logic::TopTag>, kr::description_logic::Repository>>);
static_assert(std::same_as<kr::description_logic::grammar::RoleView<kr::description_logic::InverseTag>,
                           urd::index_view<kr::description_logic::Role<GrammarFamily, kr::description_logic::InverseTag>, kr::description_logic::grammar::Repository>>);
static_assert(std::same_as<kr::description_logic::cnf_grammar::ConceptView<kr::description_logic::TopTag>,
                           urd::index_view<kr::description_logic::Concept<CnfGrammarFamily, kr::description_logic::TopTag>, kr::description_logic::cnf_grammar::Repository>>);

}  // namespace

TEST(RunirKrDescriptionLogicConcept, RoutesUnaryBinaryAndNumberRestrictionData)
{
    // The children name no records: read as the record holds them (a view of one is checked).
    using Concept = kr::description_logic::Constructor<kr::description_logic::ConceptTag>;
    using Role = kr::description_logic::Constructor<kr::description_logic::RoleTag>;
    auto planning_repository = std::make_shared<tyr::formalism::Repository>();
    auto repository_features = std::make_shared<kr::features::Repository>(planning_repository);
    auto repository = repository_features->pointer<kr::description_logic::Repository>();

    auto unary_data = urd::data<kr::description_logic::Concept<SemanticFamily, kr::description_logic::NegationTag>>(urd::index<Concept>(3));
    const auto unary = repository->insert(unary_data).first;
    EXPECT_EQ((*repository)[unary.index()]->operand, urd::index<Concept>(3));

    auto binary_data = urd::data<kr::description_logic::Concept<SemanticFamily, kr::description_logic::ValueRestrictionTag>>(urd::index<Role>(1), urd::index<Concept>(2));
    const auto binary = repository->insert(binary_data).first;
    EXPECT_EQ((*repository)[binary.index()]->role, urd::index<Role>(1));
    EXPECT_EQ((*repository)[binary.index()]->qualifier, urd::index<Concept>(2));

    auto restriction_data = urd::data<kr::description_logic::Concept<SemanticFamily, kr::description_logic::AtLeastNumberRestrictionTag>>(5, urd::index<Role>(4));
    const auto restriction = repository->insert(restriction_data).first;
    EXPECT_EQ(restriction.n(), 5);
    EXPECT_EQ((*repository)[restriction.index()]->role, urd::index<Role>(4));
}

TEST(RunirKrDescriptionLogicRole, RoutesUnaryAndMixedBinaryData)
{
    using Concept = kr::description_logic::Constructor<kr::description_logic::ConceptTag>;
    using Role = kr::description_logic::Constructor<kr::description_logic::RoleTag>;
    auto planning_repository = std::make_shared<tyr::formalism::Repository>();
    auto repository_features = std::make_shared<kr::features::Repository>(planning_repository);
    auto repository = repository_features->pointer<kr::description_logic::Repository>();

    auto unary_data = urd::data<kr::description_logic::Role<SemanticFamily, kr::description_logic::InverseTag>>(urd::index<Role>(3));
    const auto unary = repository->insert(unary_data).first;
    EXPECT_EQ((*repository)[unary.index()]->operand, urd::index<Role>(3));

    auto binary_data = urd::data<kr::description_logic::Role<SemanticFamily, kr::description_logic::RestrictionTag>>(urd::index<Role>(1), urd::index<Concept>(2));
    const auto binary = repository->insert(binary_data).first;
    EXPECT_EQ((*repository)[binary.index()]->role, urd::index<Role>(1));
    EXPECT_EQ((*repository)[binary.index()]->qualifier, urd::index<Concept>(2));
}

}  // namespace runir::tests::description_logic_constructors
