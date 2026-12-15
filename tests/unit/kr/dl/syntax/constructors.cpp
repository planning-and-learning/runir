// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include <array>
#include <boost/mp11.hpp>
#include <concepts>
#include <gtest/gtest.h>
#include <runir/kr/dl/syntax/cnf_grammar/constructor_repository.hpp>
#include <runir/kr/dl/syntax/grammar/constructor_repository.hpp>
#include <runir/kr/dl/syntax/repository.hpp>
#include <tyr/formalism/repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::dl_constructors
{

namespace
{

// The constructor records of the three families: the semantic constructors, grammars and CNF grammars.

using SemanticFamily = kr::dl::SemanticFamily;
using GrammarFamily = kr::dl::grammar::GrammarFamily;
using CnfGrammarFamily = kr::dl::cnf_grammar::CnfGrammarFamily;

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
    return records_and_views<Repository>(kr::dl::RecordTypes<F, kr::dl::ConceptTag> {})
           && records_and_views<Repository>(kr::dl::RecordTypes<F, kr::dl::RoleTag> {})
           && records_and_views<Repository>(kr::dl::RecordTypes<F, kr::dl::BooleanTag> {})
           && records_and_views<Repository>(kr::dl::RecordTypes<F, kr::dl::NumericalTag> {});
}

static_assert(family_records_and_views<SemanticFamily, kr::dl::ConstructorRepository>());
static_assert(family_records_and_views<GrammarFamily, kr::dl::grammar::ConstructorRepository>());
static_assert(family_records_and_views<CnfGrammarFamily, kr::dl::cnf_grammar::ConstructorRepository>());

/// The records of the base constructors have the same members in every family; only their operand types differ.
template<template<typename, typename> typename Record, typename... Tags>
consteval bool same_shapes(boost::mp11::mp_list<Tags...>)
{
    return ((members<urd::data<Record<SemanticFamily, Tags>>> == members<urd::data<Record<GrammarFamily, Tags>>>
             && members<urd::data<Record<GrammarFamily, Tags>>> == members<urd::data<Record<CnfGrammarFamily, Tags>>>)
            && ...);
}

static_assert(same_shapes<kr::dl::Concept>(kr::dl::BaseConceptConstructorTags {}));
static_assert(same_shapes<kr::dl::Role>(kr::dl::BaseRoleConstructorTags {}));
static_assert(same_shapes<kr::dl::Boolean>(kr::dl::BaseBooleanConstructorTags {}));
static_assert(same_shapes<kr::dl::Numerical>(kr::dl::BaseNumericalConstructorTags {}));

// Registers, arguments, comparisons, constants and arithmetic are semantic constructors only.
static_assert(kr::dl::ConstructorOf<kr::dl::RegisterTag, SemanticFamily, kr::dl::ConceptTag>);
static_assert(!kr::dl::ConstructorOf<kr::dl::RegisterTag, GrammarFamily, kr::dl::ConceptTag>);
static_assert(!kr::dl::ConstructorOf<kr::dl::ArgumentTag<kr::dl::RoleTag>, CnfGrammarFamily, kr::dl::RoleTag>);
static_assert(!kr::dl::ConstructorOf<kr::dl::AddTag, GrammarFamily, kr::dl::NumericalTag>);

// Each tree names its views of the records.
static_assert(
    std::same_as<kr::dl::ConceptView<kr::dl::TopTag>, urd::index_view<kr::dl::Concept<SemanticFamily, kr::dl::TopTag>, kr::dl::ConstructorRepository>>);
static_assert(std::same_as<kr::dl::grammar::RoleView<kr::dl::InverseTag>,
                           urd::index_view<kr::dl::Role<GrammarFamily, kr::dl::InverseTag>, kr::dl::grammar::ConstructorRepository>>);
static_assert(std::same_as<kr::dl::cnf_grammar::NumericalView<kr::dl::CountTag>,
                           urd::index_view<kr::dl::Numerical<CnfGrammarFamily, kr::dl::CountTag>, kr::dl::cnf_grammar::ConstructorRepository>>);

}  // namespace

TEST(RunirKrDlConcept, RoutesUnaryBinaryAndNumberRestrictionData)
{
    // The children name no records: read as the record holds them (a view of one is checked).
    using Concept = kr::dl::Constructor<kr::dl::ConceptTag>;
    using Role = kr::dl::Constructor<kr::dl::RoleTag>;
    auto planning_repository = std::make_shared<tyr::formalism::Repository>();
    auto repository = std::make_shared<kr::dl::ConstructorRepository>(planning_repository);

    auto unary_data = urd::data<kr::dl::Concept<SemanticFamily, kr::dl::NegationTag>>(urd::index<Concept>(3));
    const auto unary = repository->insert(unary_data).first;
    EXPECT_EQ((*repository)[unary.index()]->operand, urd::index<Concept>(3));

    auto binary_data = urd::data<kr::dl::Concept<SemanticFamily, kr::dl::ValueRestrictionTag>>(urd::index<Role>(1), urd::index<Concept>(2));
    const auto binary = repository->insert(binary_data).first;
    EXPECT_EQ((*repository)[binary.index()]->role, urd::index<Role>(1));
    EXPECT_EQ((*repository)[binary.index()]->qualifier, urd::index<Concept>(2));

    auto restriction_data = urd::data<kr::dl::Concept<SemanticFamily, kr::dl::AtLeastNumberRestrictionTag>>(5, urd::index<Role>(4));
    const auto restriction = repository->insert(restriction_data).first;
    EXPECT_EQ(restriction.n(), 5);
    EXPECT_EQ((*repository)[restriction.index()]->role, urd::index<Role>(4));
}

TEST(RunirKrDlRole, RoutesUnaryAndMixedBinaryData)
{
    using Concept = kr::dl::Constructor<kr::dl::ConceptTag>;
    using Role = kr::dl::Constructor<kr::dl::RoleTag>;
    auto planning_repository = std::make_shared<tyr::formalism::Repository>();
    auto repository = std::make_shared<kr::dl::ConstructorRepository>(planning_repository);

    auto unary_data = urd::data<kr::dl::Role<SemanticFamily, kr::dl::InverseTag>>(urd::index<Role>(3));
    const auto unary = repository->insert(unary_data).first;
    EXPECT_EQ((*repository)[unary.index()]->operand, urd::index<Role>(3));

    auto binary_data = urd::data<kr::dl::Role<SemanticFamily, kr::dl::RestrictionTag>>(urd::index<Role>(1), urd::index<Concept>(2));
    const auto binary = repository->insert(binary_data).first;
    EXPECT_EQ((*repository)[binary.index()]->role, urd::index<Role>(1));
    EXPECT_EQ((*repository)[binary.index()]->qualifier, urd::index<Concept>(2));
}

TEST(RunirKrDlBoolean, RoutesConstantUnaryAndBinaryData)
{
    using Constructor = kr::dl::Constructor<kr::dl::BooleanTag>;
    auto planning_repository = std::make_shared<tyr::formalism::Repository>();
    auto repository = std::make_shared<kr::dl::ConstructorRepository>(planning_repository);

    auto constant_data = urd::data<kr::dl::Boolean<SemanticFamily, kr::dl::BooleanConstantTag>>(true);
    const auto constant = repository->insert(constant_data).first;
    EXPECT_TRUE(constant.value());

    auto unary_data = urd::data<kr::dl::Boolean<SemanticFamily, kr::dl::NotTag>>(urd::index<Constructor>(4));
    const auto unary = repository->insert(unary_data).first;
    EXPECT_EQ((*repository)[unary.index()]->operand, urd::index<Constructor>(4));

    auto binary_data = urd::data<kr::dl::Boolean<SemanticFamily, kr::dl::AndTag>>(urd::index<Constructor>(1), urd::index<Constructor>(2));
    const auto binary = repository->insert(binary_data).first;
    EXPECT_EQ((*repository)[binary.index()]->left_operand, urd::index<Constructor>(1));
    EXPECT_EQ((*repository)[binary.index()]->right_operand, urd::index<Constructor>(2));
}

TEST(RunirKrDlNumerical, RoutesValueBinaryAndDistanceData)
{
    using Concept = kr::dl::Constructor<kr::dl::ConceptTag>;
    using Role = kr::dl::Constructor<kr::dl::RoleTag>;
    using Numerical = kr::dl::Constructor<kr::dl::NumericalTag>;
    auto planning_repository = std::make_shared<tyr::formalism::Repository>();
    auto repository = std::make_shared<kr::dl::ConstructorRepository>(planning_repository);

    auto constant_data = urd::data<kr::dl::Numerical<SemanticFamily, kr::dl::NumericalConstantTag>>(7);
    EXPECT_EQ(repository->insert(constant_data).first.value(), 7);

    auto binary_data = urd::data<kr::dl::Numerical<SemanticFamily, kr::dl::AddTag>>(urd::index<Numerical>(1), urd::index<Numerical>(2));
    const auto binary = repository->insert(binary_data).first;
    EXPECT_EQ((*repository)[binary.index()]->left_operand, urd::index<Numerical>(1));
    EXPECT_EQ((*repository)[binary.index()]->right_operand, urd::index<Numerical>(2));

    // Vertices are concept-or-query and edges role-or-query variants.
    using Query = kr::dl::Query<>;
    using DistanceData = urd::data<kr::dl::Numerical<SemanticFamily, kr::dl::DistanceTag>>;
    static_assert(std::same_as<decltype(DistanceData::sources), urd::index_variant<boost::mp11::mp_list<Concept, Query>>>);
    static_assert(std::same_as<decltype(DistanceData::edges), urd::index_variant<boost::mp11::mp_list<Role, Query>>>);
    static_assert(std::same_as<decltype(DistanceData::targets), urd::index_variant<boost::mp11::mp_list<Concept, Query>>>);
    auto distance_data = DistanceData();
    distance_data.sources = urd::index<Concept>(3);
    distance_data.edges = urd::index<Query>(4);
    distance_data.targets = urd::index<Query>(5);
    // Its children name no records (a view of one is checked; an insert reads their columns): read as the record holds them.
    EXPECT_EQ(cista::get<urd::index<Concept>>(distance_data.sources), urd::index<Concept>(3));
    EXPECT_EQ(cista::get<urd::index<Query>>(distance_data.edges), urd::index<Query>(4));
    EXPECT_EQ(cista::get<urd::index<Query>>(distance_data.targets), urd::index<Query>(5));
    EXPECT_TRUE(cista::holds_alternative<urd::index<Query>>(distance_data.edges));
}

namespace
{

/// A grammar tree: its family, non-terminals and repository.
template<typename F, template<typename> typename NonTerminalTemplate, typename R>
struct GrammarTree
{
    using Family = F;
    template<typename Category>
    using NonTerminal = NonTerminalTemplate<Category>;
    using Repository = R;
};

template<typename Tree>
class RunirKrDlGrammarNumerical : public testing::Test
{
};

}  // namespace

using GrammarTrees = testing::Types<GrammarTree<GrammarFamily, kr::dl::grammar::NonTerminal, kr::dl::grammar::ConstructorRepository>,
                                    GrammarTree<CnfGrammarFamily, kr::dl::cnf_grammar::NonTerminal, kr::dl::cnf_grammar::ConstructorRepository>>;
TYPED_TEST_SUITE(RunirKrDlGrammarNumerical, GrammarTrees);

TYPED_TEST(RunirKrDlGrammarNumerical, ExposesDistanceOperands)
{
    using F = typename TypeParam::Family;
    using ConceptOperand = kr::dl::operand_t<F, kr::dl::ConceptTag>;
    using RoleOperand = kr::dl::operand_t<F, kr::dl::RoleTag>;
    auto planning_repository = std::make_shared<tyr::formalism::Repository>();
    auto repository = std::make_shared<typename TypeParam::Repository>(planning_repository);

    auto source_data = urd::data<typename TypeParam::template NonTerminal<kr::dl::ConceptTag>>(std::string("source"));
    auto role_data = urd::data<typename TypeParam::template NonTerminal<kr::dl::RoleTag>>(std::string("role"));
    auto target_data = urd::data<typename TypeParam::template NonTerminal<kr::dl::ConceptTag>>(std::string("target"));
    const auto source = repository->insert(source_data).first;
    const auto role = repository->insert(role_data).first;
    const auto target = repository->insert(target_data).first;
    auto distance_data =
        urd::data<kr::dl::Numerical<F, kr::dl::DistanceTag>>(ConceptOperand(source.index()), RoleOperand(role.index()), ConceptOperand(target.index()));
    const auto distance = repository->insert(distance_data).first;

    // A grammar operand resolves to its non-terminal's view, or (grammars) to the variant holding it.
    EXPECT_EQ(distance.sources(), urd::resolve(ConceptOperand(source.index()), *repository));
    EXPECT_EQ(distance.edges(), urd::resolve(RoleOperand(role.index()), *repository));
    EXPECT_EQ(distance.targets(), urd::resolve(ConceptOperand(target.index()), *repository));
}

}  // namespace runir::tests::dl_constructors
