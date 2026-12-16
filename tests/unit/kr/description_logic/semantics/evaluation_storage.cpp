// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "planning_fixtures.hpp"
#include "record_copy.hpp"
#include "runir/kr/description_logic/syntax/datas.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/evaluation.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"
#include "denotation_builders.hpp"

#include <algorithm>
#include <array>
#include <concepts>
#include <filesystem>
#include <gtest/gtest.h>
#include <ranges>
#include <runir/kr/relational/semantics/join_index.hpp>
#include <runir/kr/relational/syntax/repository.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/description_logic/semantics/builder.hpp>
#include <runir/kr/description_logic/semantics/denotation_repository.hpp>
#include <runir/kr/description_logic/semantics/denotation_view.hpp>
#include <runir/kr/description_logic/semantics/evaluation_storage.hpp>
#include <runir/kr/description_logic/semantics/interning.hpp>
#include <runir/kr/description_logic/adaptors/syntax/parser.hpp>
#include <span>
#include <stdexcept>
#include <string>
#include <tuple>
#include <tyr/formalism/object_data.hpp>
#include <tyr/planning/successors/successor_generator.hpp>
#include <urd/bits.hpp>
#include <urd/elements/copy.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <yggdrasil/formalism/copy.hpp>

namespace runir::tests
{
namespace
{
using ObjectIndex = urd::index<tyr::formalism::Object>;

using GroundContext = kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>;

struct InvalidResultContext : GroundContext
{
    [[nodiscard]] int for_result(bool) const;
};

struct WrongKindContext : GroundContext
{
    [[nodiscard]] kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag> child_context() const;
};

static_assert(kr::description_logic::semantics::StateEvaluationContextConcept<GroundContext, tyr::GroundTag>);
static_assert(!kr::description_logic::semantics::StateEvaluationContextConcept<InvalidResultContext, tyr::GroundTag>);
static_assert(!kr::description_logic::semantics::StateEvaluationContextConcept<WrongKindContext, tyr::GroundTag>);

constexpr auto acquires_builder = []<typename T, typename... Args>()
{ return requires(kr::description_logic::semantics::Builder& builder, Args&&... args) { builder.template builder<T>(std::forward<Args>(args)...); }; };
static_assert(acquires_builder.template operator()<kr::description_logic::semantics::Denotation<kr::description_logic::ConceptTag>, ygg::uint_t>());
static_assert(acquires_builder.template operator()<kr::description_logic::semantics::Denotation<kr::description_logic::BooleanTag>, bool>());
static_assert(!acquires_builder.template operator()<ygg::Relation<ygg::Schema>, std::span<const urd::index<ygg::Column>>>());
static_assert(!acquires_builder.template operator()<int>());
static_assert(!acquires_builder.template operator()<kr::description_logic::semantics::Denotation<kr::description_logic::ConceptTag>, std::string>());

auto query_search()
{
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/description_logic/query";
    return make_ground_context(directory / "domain.pddl", directory / "task.pddl");
}

TEST(RunirEvaluationStorage, DenotationBuildersInternValuesAndUpdateTheirIndices)
{
    const auto search = query_search();
    auto repository = kr::description_logic::semantics::DenotationRepository(search->task->repository());
    auto builder = kr::description_logic::semantics::Builder();
    const auto check = [&]<kr::description_logic::ValueCategoryTag Category>()
    {
        using Denotation = kr::description_logic::semantics::Denotation<Category>;
        auto source = urd::builder<Denotation, runir::kr::description_logic::semantics::DenotationRepository>();
        if constexpr (kr::description_logic::ConceptOrRoleTag<Category>)
        {
            kr::description_logic::semantics::initialize(source, 3, builder.records());
            if constexpr (std::same_as<Category, kr::description_logic::ConceptTag>)
                source.get().set(1);
            else
                source.get(urd::index<tyr::formalism::Object>(0)).set(2);
        }
        else if constexpr (std::same_as<Category, kr::description_logic::BooleanTag>)
            source.get() = true;
        else
            source.get() = 7;
        const auto expected = runir::tests::copy_denotation(source, builder, repository);
        const auto [view, inserted] = repository.insert(source, builder.records());
        EXPECT_TRUE(inserted);
        EXPECT_EQ(&view.context(), &repository);
        EXPECT_TRUE((urd::EqualTo<urd::builder<Denotation, runir::kr::description_logic::semantics::DenotationRepository>> {}(source, expected)));

        source.index = {};
        const auto [duplicate, duplicate_inserted] = repository.insert(source, builder.records());
        EXPECT_FALSE(duplicate_inserted);
        EXPECT_EQ(duplicate, view);
        EXPECT_EQ(repository.size<Denotation>(), 1);

        if constexpr (kr::description_logic::ConceptOrRoleTag<Category>)
            kr::description_logic::semantics::initialize(source, 0, builder.records());
        else
            source.initialize(0);
        if constexpr (std::same_as<Category, kr::description_logic::ConceptTag>)
        {
            EXPECT_EQ(view.value().count(), 1);
            EXPECT_TRUE(view.value().test(1));
        }
        else if constexpr (std::same_as<Category, kr::description_logic::RoleTag>)
        {
            EXPECT_EQ(view.num_objects(), 3);
            EXPECT_EQ(view.values().bits().storage_bits().count(), 1);
            EXPECT_TRUE(view.value(urd::index<tyr::formalism::Object>(0)).test(2));
        }
        else
            EXPECT_EQ(view.value(), expected.value);
    };
    check.template operator()<kr::description_logic::BooleanTag>();
    check.template operator()<kr::description_logic::NumericalTag>();
    check.template operator()<kr::description_logic::ConceptTag>();
    check.template operator()<kr::description_logic::RoleTag>();
}

TEST(RunirEvaluationStorage, DenotationBuildersExposeReadOnlyValuesAndMatchIndexedIteration)
{
    constexpr auto digits = static_cast<ygg::uint_t>(urd::bitset_span<const ygg::uint_t>::Digits);
    constexpr auto num_objects = digits + 3;
    auto formalism = std::make_shared<tyr::formalism::Repository>();
    for (ygg::uint_t i = 0; i < num_objects; ++i)
    {
        auto object = urd::data<tyr::formalism::Object>("object" + std::to_string(i));
        (void) formalism->insert(object);
    }
    auto repository = kr::description_logic::semantics::DenotationRepository(formalism);
    auto scratch = kr::description_logic::semantics::Builder();
    const auto object = [&](ygg::uint_t index) { return urd::resolve(ObjectIndex(index), *formalism); };

    auto boolean =
        urd::builder<kr::description_logic::semantics::Denotation<kr::description_logic::BooleanTag>, runir::kr::description_logic::semantics::DenotationRepository> { .index = {}, .value = true };
    auto numerical =
        urd::builder<kr::description_logic::semantics::Denotation<kr::description_logic::NumericalTag>, runir::kr::description_logic::semantics::DenotationRepository> { .index = {}, .value = 7 };
    const auto boolean_view = urd::resolve(boolean, repository);
    const auto numerical_view = urd::resolve(numerical, repository);
    static_assert(std::same_as<decltype(boolean_view.value()), bool>);
    static_assert(std::same_as<decltype(numerical_view.value()), ygg::uint_t>);
    EXPECT_TRUE(boolean_view.value());
    EXPECT_EQ(numerical_view.value(), 7);
    EXPECT_EQ(&numerical_view.context(), &repository);

    const auto check = [&]<kr::description_logic::ConceptOrRoleTag Category>()
    {
        auto builder = runir::tests::make_denotation<kr::description_logic::semantics::Denotation<Category>>(num_objects, scratch);
        const auto borrowed = urd::resolve(builder, repository);
        EXPECT_EQ(borrowed.views().begin(), borrowed.views().end());
        EXPECT_FALSE(borrowed.values().bits().storage_bits().any());
        EXPECT_EQ(borrowed.values().bits().storage_bits().count(), 0);
        EXPECT_EQ(borrowed.num_objects(), num_objects);
        EXPECT_EQ(&borrowed.context(), &repository);

        const auto expected = [&]
        {
            if constexpr (std::same_as<Category, kr::description_logic::ConceptTag>)
            {
                static_assert(std::same_as<decltype(borrowed.value()), urd::bitset_span<const ygg::uint_t>>);
                builder.get().set(0);
                builder.get().set(digits);
                builder.get().set(num_objects - 1);
                return std::array { object(0), object(digits), object(num_objects - 1) };
            }
            else
            {
                static_assert(std::same_as<decltype(borrowed.value(ObjectIndex(0))), urd::bitset_span<const ygg::uint_t>>);
                static_assert(std::same_as<decltype(borrowed.values().bits().storage_bits()), urd::bitset_span<const ygg::uint_t>>);
                builder.get(urd::index<tyr::formalism::Object>(0)).set(num_objects - 1);
                builder.get(urd::index<tyr::formalism::Object>(digits)).set(1);
                builder.get(urd::index<tyr::formalism::Object>(num_objects - 1)).set(digits);
                return std::array { std::pair(object(0), object(num_objects - 1)),
                                    std::pair(object(digits), object(1)),
                                    std::pair(object(num_objects - 1), object(digits)) };
            }
        }();
        const auto indexed = repository.insert(builder, scratch.records()).first;
        EXPECT_EQ(indexed.num_objects(), num_objects);
        EXPECT_EQ(&indexed.context().template get<tyr::formalism::Repository>(), formalism.get());
        EXPECT_TRUE(borrowed.values().bits().storage_bits().any());
        EXPECT_EQ(borrowed.values().bits().storage_bits().count(), expected.size());
        EXPECT_EQ(indexed.values().bits().storage_bits().count(), expected.size());
        EXPECT_TRUE(std::ranges::equal(borrowed.views(), expected));
        EXPECT_TRUE(std::ranges::equal(indexed.views(), expected));
        static_assert(std::ranges::borrowed_range<decltype(borrowed.views())> && std::ranges::borrowed_range<decltype(indexed.indices())>);
        auto borrowed_iterator = urd::resolve(builder, repository).views().begin();
        auto indexed_iterator = kr::description_logic::semantics::DenotationView<Category>(indexed).views().begin();
        for (const auto& value : expected)
        {
            ASSERT_NE(borrowed_iterator, borrowed.views().end());
            ASSERT_NE(indexed_iterator, indexed.views().end());
            EXPECT_EQ(*borrowed_iterator++, value);
            EXPECT_EQ(*indexed_iterator++, value);
        }
        EXPECT_EQ(borrowed_iterator, borrowed.views().end());
        EXPECT_EQ(indexed_iterator, indexed.views().end());
        if constexpr (std::same_as<Category, kr::description_logic::RoleTag>)
        {
            const auto borrowed_row = borrowed.views_from(object(0));
            const auto indexed_row = indexed.views_from(object(0));
            static_assert(std::ranges::forward_range<decltype(borrowed_row)>);
            static_assert(std::ranges::forward_range<decltype(indexed_row)>);
            const auto targets = std::array { object(num_objects - 1) };
            EXPECT_TRUE(std::ranges::equal(borrowed_row, targets));
            EXPECT_TRUE(std::ranges::equal(indexed_row, targets));
            EXPECT_TRUE(borrowed.views_from(object(1)).empty());
            EXPECT_TRUE(indexed.views_from(object(1)).empty());
            // Row iterators borrow storage directly, not the temporary view or range.
            auto borrowed_target = urd::resolve(builder, repository).views_from(object(0)).begin();
            auto indexed_target = kr::description_logic::semantics::DenotationView<Category>(indexed).views_from(object(0)).begin();
            EXPECT_EQ(*borrowed_target++, targets.front());
            EXPECT_EQ(*indexed_target++, targets.front());
            EXPECT_EQ(borrowed_target, borrowed_row.end());
            EXPECT_EQ(indexed_target, indexed_row.end());
        }
    };
    check.template operator()<kr::description_logic::ConceptTag>();
    check.template operator()<kr::description_logic::RoleTag>();
}

TEST(RunirEvaluationStorage, RegisterInterningUsesRepositoryOwnershipAndPreservesRecordValues)
{
    const auto search = query_search();
    const auto formalism = search->task->repository();
    const auto objects = search->task->domain().domain().constants();
    auto repository = kr::description_logic::semantics::DenotationRepository(formalism);
    auto other_repository = kr::description_logic::semantics::DenotationRepository(formalism);
    auto builder = kr::description_logic::semantics::Builder();
    auto values = urd::data<kr::description_logic::semantics::RegisterValues>();
    values.index = urd::index<kr::description_logic::semantics::RegisterValues>(42);
    values.concept_values.resize(2);
    values.concept_values[0] = objects[0].index();
    values.role_values.emplace_back(::cista::pair { objects[1].index(), objects[2].index() });
    const auto expected_index = values.index;
    const auto expected = runir::tests::copy_fields(values);
    const auto borrowed = urd::resolve(values, repository);
    const auto view = repository.view(urd::copy(borrowed, repository, builder.records()));
    EXPECT_EQ(&view.context(), &repository);
    EXPECT_TRUE(urd::EqualTo<urd::data<kr::description_logic::semantics::RegisterValues>> {}(*repository[view.index()], expected));
    EXPECT_EQ(urd::copy(borrowed, repository, builder.records()), view.index());  // interned once
    EXPECT_EQ(urd::copy(view, repository, builder.records()), view.index());      // its own
    EXPECT_EQ(repository.size<kr::description_logic::semantics::RegisterValues>(), 1);
    EXPECT_EQ(values.index, expected_index);
    EXPECT_TRUE(urd::EqualTo<urd::data<kr::description_logic::semantics::RegisterValues>> {}(values, expected));

    auto other_values = runir::tests::copy_fields(expected);
    other_values.concept_values[0] = objects[1].index();
    const auto occupied = other_repository.insert(other_values).first;
    ASSERT_NE(other_repository.layer(), repository.layer());
    ASSERT_EQ(occupied.index(), view.index());
    const auto transferred = other_repository.view(urd::copy(view, other_repository, builder.records()));
    EXPECT_EQ(&transferred.context(), &other_repository);
    EXPECT_NE(transferred.index(), occupied.index());
    EXPECT_TRUE(urd::EqualTo<urd::data<kr::description_logic::semantics::RegisterValues>> {}(*other_repository[transferred.index()], expected));
    EXPECT_EQ(urd::copy(view, other_repository, builder.records()), transferred.index());
    EXPECT_EQ(other_repository.size<kr::description_logic::semantics::RegisterValues>(), 2);

    const auto foreign_search = query_search();
    auto foreign_repository = kr::description_logic::semantics::DenotationRepository(foreign_search->task->repository());
    EXPECT_THROW((void) urd::copy(borrowed, foreign_repository, builder.records()), std::invalid_argument);
    EXPECT_EQ(foreign_repository.size<kr::description_logic::semantics::RegisterValues>(), 0);
    auto foreign_values = runir::tests::copy_fields(expected);
    const auto foreign_view = foreign_repository.insert(foreign_values).first;
    EXPECT_THROW((void) urd::copy(foreign_view, repository, builder.records()), std::invalid_argument);
    EXPECT_EQ(repository.size<kr::description_logic::semantics::RegisterValues>(), 1);
}

TEST(RunirEvaluationStorage, RegisterExtractionClearsIdentityAndRetainsBuffers)
{
    const auto search = query_search();
    const auto formalism = search->task->repository();
    const auto objects = search->task->domain().domain().constants();
    auto repository = kr::description_logic::semantics::DenotationRepository(formalism);
    auto values = urd::data<kr::description_logic::semantics::RegisterValues>();
    values.concept_values.resize(2);
    values.concept_values[0] = objects[0].index();
    values.role_values.emplace_back(::cista::pair { objects[1].index(), objects[2].index() });
    const auto view = repository.insert(values).first;
    auto extracted = urd::data<kr::description_logic::semantics::RegisterValues>();
    extracted.index = view.index();
    kr::description_logic::semantics::assign(extracted, view);
    EXPECT_EQ(extracted.index, urd::index<kr::description_logic::semantics::RegisterValues>());
    EXPECT_TRUE(urd::EqualTo<urd::data<kr::description_logic::semantics::RegisterValues>> {}(extracted, values));
    const auto concept_buffer = extracted.concept_values.data();
    const auto concept_capacity = extracted.concept_values.capacity();
    const auto role_buffer = extracted.role_values.data();
    const auto role_capacity = extracted.role_values.capacity();

    values.concept_values.resize(1);
    values.concept_values[0] = objects[2].index();
    values.role_values[0].reset();
    extracted.index = view.index();
    kr::description_logic::semantics::assign(extracted, urd::resolve(values, repository));
    EXPECT_EQ(extracted.index, urd::index<kr::description_logic::semantics::RegisterValues>());
    EXPECT_TRUE(urd::EqualTo<urd::data<kr::description_logic::semantics::RegisterValues>> {}(extracted, values));
    EXPECT_EQ(extracted.concept_values.data(), concept_buffer);
    EXPECT_EQ(extracted.concept_values.capacity(), concept_capacity);
    EXPECT_EQ(extracted.role_values.data(), role_buffer);
    EXPECT_EQ(extracted.role_values.capacity(), role_capacity);
    EXPECT_EQ(repository[view.index()]->concept_values.size(), 2);
    EXPECT_EQ(repository[view.index()]->concept_values[0].value(), objects[0].index());
    EXPECT_TRUE(repository[view.index()]->role_values[0].has_value());

    extracted.index = view.index();
    kr::description_logic::semantics::assign(extracted, urd::resolve(extracted, repository));
    EXPECT_EQ(extracted.index, urd::index<kr::description_logic::semantics::RegisterValues>());
    EXPECT_EQ(extracted.concept_values.data(), concept_buffer);
    EXPECT_TRUE(urd::EqualTo<urd::data<kr::description_logic::semantics::RegisterValues>> {}(extracted, values));
}

TEST(RunirEvaluationStorage, DenotationConversionsResolvePayloadsAndReuseDestinationBuffers)
{
    const auto search = query_search();
    auto source_repository = kr::description_logic::semantics::DenotationRepository(search->task->repository());
    auto target_repository = kr::description_logic::semantics::DenotationRepository(search->task->repository());
    auto scratch = kr::description_logic::semantics::Builder();
    const auto check = [&]<kr::description_logic::ValueCategoryTag Category>()
    {
        using D = kr::description_logic::semantics::Denotation<Category>;
        auto payload = urd::builder<D, runir::kr::description_logic::semantics::DenotationRepository>();
        if constexpr (kr::description_logic::ConceptOrRoleTag<Category>)
        {
            kr::description_logic::semantics::initialize(payload, 3, scratch.records());
            if constexpr (std::same_as<Category, kr::description_logic::ConceptTag>)
                payload.get().set(1);
            else
                payload.get(urd::index<tyr::formalism::Object>(1)).set(2);
        }
        else
            payload.value = 1;
        const auto source = source_repository.insert(payload, scratch.records()).first;
        auto destination = urd::builder<D, runir::kr::description_logic::semantics::DenotationRepository>();
        kr::description_logic::semantics::assign(destination, source, scratch.records());  // read as the payload is
        EXPECT_TRUE((urd::EqualTo<urd::builder<D, runir::kr::description_logic::semantics::DenotationRepository>> {}(destination, payload)));
        EXPECT_EQ(destination.index, urd::index<D>());
        if constexpr (kr::description_logic::ConceptOrRoleTag<Category>)
        {
            const auto* buffer = runir::tests::own_words(destination).data();
            kr::description_logic::semantics::assign(destination, source, scratch.records());
            EXPECT_EQ(runir::tests::own_words(destination).data(), buffer);
        }

        if constexpr (kr::description_logic::ConceptOrRoleTag<Category>)
            kr::description_logic::semantics::initialize(payload, 0, scratch.records());
        else
            payload.initialize(0);
        const auto unrelated = target_repository.insert(payload, scratch.records()).first;
        const auto size = target_repository.size<D>();
        const auto copied = target_repository.view(urd::copy(source, target_repository, scratch.records()));
        EXPECT_EQ(target_repository.size<D>(), size + 1);
        EXPECT_NE(copied.index(), unrelated.index());
        EXPECT_EQ(&copied.context(), &target_repository);
        EXPECT_EQ(urd::copy(source, target_repository, scratch.records()), copied.index());  // interned once
        EXPECT_EQ(urd::copy(copied, target_repository, scratch.records()), copied.index());  // its own

        source_repository.reset();
        kr::description_logic::semantics::assign(payload, copied, scratch.records());
        EXPECT_TRUE((urd::EqualTo<urd::builder<D, runir::kr::description_logic::semantics::DenotationRepository>> {}(destination, payload)));
    };
    check.template operator()<kr::description_logic::BooleanTag>();
    check.template operator()<kr::description_logic::NumericalTag>();
    check.template operator()<kr::description_logic::ConceptTag>();
    check.template operator()<kr::description_logic::RoleTag>();
}

TEST(RunirEvaluationStorage, TypedRegisterAssignmentPreservesBuffersAndClearsIdentity)
{
    const auto search = query_search();
    const auto objects = search->task->domain().domain().constants();
    auto values = urd::data<kr::description_logic::semantics::RegisterValues>();
    values.concept_values.resize(2);
    values.role_values.resize(2);
    values.concept_values[0] = objects[0].index();
    const auto concept_buffer = values.concept_values.data();
    const auto role_buffer = values.role_values.data();

    values.index = urd::index<kr::description_logic::semantics::RegisterValues>(42);
    kr::description_logic::semantics::assign_register(values, kr::description_logic::RegisterIdentifier<kr::description_logic::ConceptTag>(1), objects[1]);
    EXPECT_EQ(values.index, urd::index<kr::description_logic::semantics::RegisterValues>());
    EXPECT_EQ(values.concept_values[0].value(), objects[0].index());
    EXPECT_EQ(values.concept_values[1].value(), objects[1].index());

    values.index = urd::index<kr::description_logic::semantics::RegisterValues>(42);
    kr::description_logic::semantics::assign_register(values, kr::description_logic::RegisterIdentifier<kr::description_logic::RoleTag>(1), std::pair(objects[1], objects[2]));
    EXPECT_EQ(values.index, urd::index<kr::description_logic::semantics::RegisterValues>());
    EXPECT_FALSE(values.role_values[0].has_value());
    EXPECT_EQ(values.role_values[1].value().first, objects[1].index());
    EXPECT_EQ(values.role_values[1].value().second, objects[2].index());
    EXPECT_EQ(values.concept_values.data(), concept_buffer);
    EXPECT_EQ(values.role_values.data(), role_buffer);

    values.index = urd::index<kr::description_logic::semantics::RegisterValues>(42);
    const auto expected_index = values.index;
    const auto expected = runir::tests::copy_fields(values);
    EXPECT_THROW(kr::description_logic::semantics::assign_register(values, kr::description_logic::RegisterIdentifier<kr::description_logic::ConceptTag>(2), objects[2]), std::out_of_range);
    EXPECT_THROW(kr::description_logic::semantics::assign_register(values, kr::description_logic::RegisterIdentifier<kr::description_logic::RoleTag>(2), std::pair(objects[2], objects[0])),
                 std::out_of_range);
    EXPECT_EQ(values.index, expected_index);
    EXPECT_TRUE(urd::EqualTo<urd::data<kr::description_logic::semantics::RegisterValues>> {}(values, expected));
}

}  // namespace
}  // namespace runir::tests
