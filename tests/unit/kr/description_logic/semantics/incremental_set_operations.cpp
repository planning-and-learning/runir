// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "denotation_builders.hpp"

#include <array>
#include <gtest/gtest.h>
#include <random>
#include "runir/kr/description_logic/semantics/incremental/evaluation_detail.hpp"
#include <string>
#include <tyr/formalism/object_data.hpp>
#include <tyr/formalism/repository.hpp>
#include <urd/bits.hpp>

namespace runir::tests
{
namespace
{

template<ygg::uint_t size>
void check_composition_and_closures()
{
    SCOPED_TRACE(size);
    constexpr auto cells = std::size_t { size } * size;
    auto repository = std::make_shared<tyr::formalism::Repository>();
    for (ygg::uint_t i = 0; i < size; ++i)
    {
        auto data = urd::data<tyr::formalism::Object>("o" + std::to_string(i));
        (void) repository->insert(data);
    }
    const auto object = [&](ygg::uint_t index) { return repository->view(urd::index<tyr::formalism::Object>(index)); };
    auto words = Words(repository);
    auto lhs = words.make<kr::description_logic::semantics::Denotation<kr::description_logic::RoleTag>>(size);
    auto rhs = words.make<kr::description_logic::semantics::Denotation<kr::description_logic::RoleTag>>(size);
    for (ygg::uint_t i = 0; i < size; ++i)
    {
        lhs.get(urd::index<tyr::formalism::Object>(i)).set((i + 1) % size);
        rhs.get(urd::index<tyr::formalism::Object>(i)).set((i + 2) % size);
    }
    auto previous_lhs = copy_denotation(lhs, words.storage, words.repository);
    auto previous_rhs = copy_denotation(rhs, words.storage, words.repository);
    auto composition = kr::description_logic::semantics::incremental::detail::DenotationState<kr::description_logic::RoleTag>();
    auto transitive = kr::description_logic::semantics::incremental::detail::DenotationState<kr::description_logic::RoleTag>();
    auto reflexive = kr::description_logic::semantics::incremental::detail::DenotationState<kr::description_logic::RoleTag>();
    auto workspace = kr::description_logic::semantics::incremental::detail::SetOperationWorkspace();
    workspace.initialize(size, words.storage.records(), words.repository);
    const auto lhs_view = urd::resolve(lhs, words.repository);
    const auto rhs_view = urd::resolve(rhs, words.repository);

    const auto check_result = [&](const kr::description_logic::semantics::incremental::detail::DenotationState<kr::description_logic::RoleTag>& output,
                                  const urd::builder<kr::description_logic::semantics::Denotation<kr::description_logic::RoleTag>, runir::kr::description_logic::semantics::DenotationRepository>& previous,
                                  const std::array<bool, cells>& expected,
                                  bool initialized)
    {
        auto added = std::array<bool, cells> {};
        auto removed = std::array<bool, cells> {};
        for (const auto& [source, target] : output.delta().added)
        {
            const auto position = static_cast<ygg::uint_t>(source.index().value) * size + static_cast<ygg::uint_t>(target.index().value);
            ASSERT_LT(position, added.size());
            EXPECT_FALSE(added[position]);
            added[position] = true;
        }
        for (const auto& [source, target] : output.delta().removed)
        {
            const auto position = static_cast<ygg::uint_t>(source.index().value) * size + static_cast<ygg::uint_t>(target.index().value);
            ASSERT_LT(position, removed.size());
            EXPECT_FALSE(removed[position]);
            removed[position] = true;
        }
        size_t count = 0;
        for (ygg::uint_t source = 0; source < size; ++source)
        {
            EXPECT_TRUE(output.result(words.repository).value(urd::index<tyr::formalism::Object>(source)).trailing_bits_zero());
            for (ygg::uint_t target = 0; target < size; ++target)
            {
                const auto position = source * size + target;
                const auto before = words.view(previous).value(urd::index<tyr::formalism::Object>(source))[target];
                EXPECT_EQ(output.result(words.repository).value(urd::index<tyr::formalism::Object>(source))[target], expected[position]);
                EXPECT_EQ(added[position], !initialized && !before && expected[position]);
                EXPECT_EQ(removed[position], !initialized && before && !expected[position]);
                count += expected[position];
            }
        }
        EXPECT_EQ(output.size(), count);
    };

    const auto check = [&](bool initialize = false)
    {
        auto lhs_delta = kr::description_logic::semantics::incremental::DenotationDelta<kr::description_logic::RoleTag>();
        auto rhs_delta = kr::description_logic::semantics::incremental::DenotationDelta<kr::description_logic::RoleTag>();
        for (ygg::uint_t source = 0; source < size; ++source)
            for (ygg::uint_t target = 0; target < size; ++target)
            {
                if (lhs.get(urd::index<tyr::formalism::Object>(source))[target] != previous_lhs.get(urd::index<tyr::formalism::Object>(source))[target])
                    (lhs.get(urd::index<tyr::formalism::Object>(source))[target] ? lhs_delta.added : lhs_delta.removed)
                        .emplace_back(object(source), object(target));
                if (rhs.get(urd::index<tyr::formalism::Object>(source))[target] != previous_rhs.get(urd::index<tyr::formalism::Object>(source))[target])
                    (rhs.get(urd::index<tyr::formalism::Object>(source))[target] ? rhs_delta.added : rhs_delta.removed)
                        .emplace_back(object(source), object(target));
            }
        const auto old_composition = initialize ? words.make<kr::description_logic::semantics::Denotation<kr::description_logic::RoleTag>>(size) :
                                                  copy_denotation(composition.builder(), words.storage, words.repository);
        const auto old_transitive = initialize ? words.make<kr::description_logic::semantics::Denotation<kr::description_logic::RoleTag>>(size) :
                                                 copy_denotation(transitive.builder(), words.storage, words.repository);
        const auto old_reflexive = initialize ? words.make<kr::description_logic::semantics::Denotation<kr::description_logic::RoleTag>>(size) :
                                                copy_denotation(reflexive.builder(), words.storage, words.repository);
        if (initialize)
        {
            kr::description_logic::semantics::incremental::detail::initialize_set(kr::description_logic::CompositionTag {}, composition, lhs_view, lhs_delta, rhs_view, rhs_delta, workspace);
            kr::description_logic::semantics::incremental::detail::initialize_set(kr::description_logic::TransitiveClosureTag {}, transitive, lhs_view, lhs_delta, workspace);
            kr::description_logic::semantics::incremental::detail::initialize_set(kr::description_logic::ReflexiveTransitiveClosureTag {}, reflexive, lhs_view, lhs_delta, workspace);
        }
        else
        {
            kr::description_logic::semantics::incremental::detail::update_set(kr::description_logic::CompositionTag {}, composition, lhs_view, lhs_delta, rhs_view, rhs_delta, workspace);
            kr::description_logic::semantics::incremental::detail::update_set(kr::description_logic::TransitiveClosureTag {}, transitive, lhs_view, lhs_delta, workspace);
            kr::description_logic::semantics::incremental::detail::update_set(kr::description_logic::ReflexiveTransitiveClosureTag {}, reflexive, lhs_view, lhs_delta, workspace);
        }

        auto expected_composition = std::array<bool, cells> {};
        auto expected_closure = std::array<bool, cells> {};
        for (ygg::uint_t source = 0; source < size; ++source)
            for (ygg::uint_t target = 0; target < size; ++target)
            {
                expected_closure[source * size + target] = lhs.get(urd::index<tyr::formalism::Object>(source))[target];
                for (ygg::uint_t middle = 0; middle < size; ++middle)
                    if (lhs.get(urd::index<tyr::formalism::Object>(source))[middle] && rhs.get(urd::index<tyr::formalism::Object>(middle))[target])
                        expected_composition[source * size + target] = true;
            }
        // Independent Floyd-Warshall reference, including nonempty paths to self.
        for (ygg::uint_t middle = 0; middle < size; ++middle)
            for (ygg::uint_t source = 0; source < size; ++source)
                for (ygg::uint_t target = 0; target < size; ++target)
                    if (expected_closure[source * size + middle] && expected_closure[middle * size + target])
                        expected_closure[source * size + target] = true;
        check_result(composition, old_composition, expected_composition, initialize);
        check_result(transitive, old_transitive, expected_closure, initialize);
        for (ygg::uint_t object_index = 0; object_index < size; ++object_index)
            expected_closure[object_index * size + object_index] = true;
        check_result(reflexive, old_reflexive, expected_closure, initialize);
        previous_lhs = copy_denotation(lhs, words.storage, words.repository);
        previous_rhs = copy_denotation(rhs, words.storage, words.repository);
    };
    check(true);
    for (const auto* output : { &composition, &transitive, &reflexive })
    {
        EXPECT_EQ(output->delta().added.capacity(), 0);
        EXPECT_EQ(output->delta().removed.capacity(), 0);
    }

    if constexpr (size >= 5)
    {
        // Repeated changed middle objects must be discovered once, including simultaneous left changes.
        rhs.get(urd::index<tyr::formalism::Object>(1)).set(0);
        rhs.get(urd::index<tyr::formalism::Object>(1)).set(1);
        rhs.get(urd::index<tyr::formalism::Object>(1)).set(size - 1);
        lhs.get(urd::index<tyr::formalism::Object>(0)).set(1);
        lhs.get(urd::index<tyr::formalism::Object>(2)).set(1);
        check();
        rhs.get(urd::index<tyr::formalism::Object>(1)).reset(0);
        rhs.get(urd::index<tyr::formalism::Object>(1)).reset(1);
        rhs.get(urd::index<tyr::formalism::Object>(2)).set(size - 1);
        lhs.get(urd::index<tyr::formalism::Object>(0)).reset(1);
        check();

        SCOPED_TRACE("directed SCC splits, merges, and a clean suffix");
        lhs.storage_bits().reset();
        lhs.get(urd::index<tyr::formalism::Object>(0)).set(1);
        lhs.get(urd::index<tyr::formalism::Object>(1)).set(2);
        lhs.get(urd::index<tyr::formalism::Object>(2)).set(1);
        lhs.get(urd::index<tyr::formalism::Object>(2)).set(3);
        lhs.get(urd::index<tyr::formalism::Object>(3)).set(size - 1);
        check();

        // The surviving cycle must not preserve reachability from the disconnected source.
        lhs.get(urd::index<tyr::formalism::Object>(0)).reset(1);
        check();
        lhs.get(urd::index<tyr::formalism::Object>(0)).set(1);
        check();

        // Split and merge the cycle while the downstream suffix stays clean.
        lhs.get(urd::index<tyr::formalism::Object>(2)).reset(1);
        check();
        lhs.get(urd::index<tyr::formalism::Object>(2)).set(1);
        check();

        // Merge the suffix into the cycle, then split it back out.
        lhs.get(urd::index<tyr::formalism::Object>(size - 1)).set(1);
        check();
        lhs.get(urd::index<tyr::formalism::Object>(size - 1)).reset(1);
        check();
        check();
    }

    auto random = std::mt19937(1009);
    for (size_t iteration = 0; iteration < 200; ++iteration)
    {
        SCOPED_TRACE(iteration);
        const auto saved_lhs = copy_denotation(lhs, words.storage, words.repository);
        const auto saved_rhs = copy_denotation(rhs, words.storage, words.repository);
        for (size_t change = 0; change < 20; ++change)
        {
            const auto source = static_cast<ygg::uint_t>(random() % size);
            const auto target = static_cast<ygg::uint_t>(random() % size);
            (random() % 2 == 0 ? lhs : rhs).get(urd::index<tyr::formalism::Object>(source)).set(target, random() % 5 == 0);
        }
        if (iteration % 23 == 0)
            lhs.storage_bits().reset();
        if (iteration % 29 == 0)
            for (ygg::uint_t object_index = 0; object_index < size; ++object_index)
                lhs.get(urd::index<tyr::formalism::Object>(object_index)).set((object_index + 1) % size);
        check();
        check();  // No changes must clear previous output deltas.
        if (iteration % 3 == 0)
        {
            lhs = copy_denotation(saved_lhs, words.storage, words.repository);
            rhs = copy_denotation(saved_rhs, words.storage, words.repository);
            check();
        }
    }
}

TEST(RunirIncrementalSetOperations, CompositionAndClosuresMatchFreshResultsAndExactDeltas)
{
    check_composition_and_closures<1>();
    check_composition_and_closures<10>();
    check_composition_and_closures<static_cast<ygg::uint_t>(urd::bitset_span<const ygg::uint_t>::Digits + 3)>();
}

TEST(RunirIncrementalSetOperations, ConceptIntersectionAndUnionAcrossWordBoundaries)
{
    constexpr auto digits = static_cast<ygg::uint_t>(urd::bitset_span<const ygg::uint_t>::Digits), size = digits + 2;
    auto repository = std::make_shared<tyr::formalism::Repository>();
    for (ygg::uint_t i = 0; i < size; ++i)
    {
        auto data = urd::data<tyr::formalism::Object>("o" + std::to_string(i));
        (void) repository->insert(data);
    }
    const auto object = [&](ygg::uint_t i) { return repository->view(urd::index<tyr::formalism::Object>(i)); };
    auto words = Words(repository);
    const auto check = [&](auto tag)
    {
        constexpr auto intersection = std::same_as<decltype(tag), kr::description_logic::IntersectionTag>;
        SCOPED_TRACE(intersection);
        auto lhs = words.make<kr::description_logic::semantics::Denotation<kr::description_logic::ConceptTag>>(size),
             rhs = words.make<kr::description_logic::semantics::Denotation<kr::description_logic::ConceptTag>>(size);
        for (const auto i : { digits - 1, digits, digits + 1 })
            lhs.get().set(i);
        for (const auto i : { ygg::uint_t { 0 }, digits, digits + 1 })
            rhs.get().set(i);
        const auto left = urd::resolve(lhs, words.repository), right = urd::resolve(rhs, words.repository);
        auto lhs_delta = kr::description_logic::semantics::incremental::DenotationDelta<kr::description_logic::ConceptTag>(), rhs_delta = lhs_delta;
        auto output = kr::description_logic::semantics::incremental::detail::DenotationState<kr::description_logic::ConceptTag>();
        auto workspace = kr::description_logic::semantics::incremental::detail::SetOperationWorkspace();
        workspace.initialize(size, words.storage.records(), words.repository);
        kr::description_logic::semantics::incremental::detail::initialize_set(tag, output, left, lhs_delta, right, rhs_delta, workspace);
        EXPECT_TRUE(output.delta().empty());
        EXPECT_EQ(output.size(), intersection ? 2 : 4);
        for (ygg::uint_t i = 0; i < size; ++i)
            EXPECT_EQ(output.contains(object(i)), i == digits || i == digits + 1 || (!intersection && (i == 0 || i == digits - 1)));
        lhs.get().reset(digits + 1);
        lhs.get().set(1);
        rhs.get().reset(digits + 1);
        rhs.get().set(digits - 1);
        lhs_delta.removed = rhs_delta.removed = { object(digits + 1) };
        lhs_delta.added = { object(1) };
        rhs_delta.added = { object(digits - 1) };
        kr::description_logic::semantics::incremental::detail::update_set(tag, output, left, lhs_delta, right, rhs_delta, workspace);
        EXPECT_TRUE(std::ranges::equal(output.delta().added, std::vector { object(intersection ? digits - 1 : 1) }));
        EXPECT_TRUE(std::ranges::equal(output.delta().removed, std::vector { object(digits + 1) }));
        for (ygg::uint_t i = 0; i < size; ++i)
            EXPECT_EQ(output.contains(object(i)), i == digits || i == digits - 1 || (!intersection && (i == 0 || i == 1)));
        EXPECT_EQ(output.size(), intersection ? 2 : 4);
        EXPECT_TRUE(output.result(words.repository).value().trailing_bits_zero());
    };
    check(kr::description_logic::IntersectionTag {});
    check(kr::description_logic::UnionTag {});
}

TEST(RunirIncrementalSetOperations, RestrictionBatchesConceptChangesWithChangedRoleRows)
{
    constexpr auto size = static_cast<ygg::uint_t>(urd::bitset_span<const ygg::uint_t>::Digits + 3);
    auto repository = std::make_shared<tyr::formalism::Repository>();
    for (ygg::uint_t i = 0; i < size; ++i)
    {
        auto data = urd::data<tyr::formalism::Object>("o" + std::to_string(i));
        (void) repository->insert(data);
    }
    const auto object = [&](ygg::uint_t i) { return repository->view(urd::index<tyr::formalism::Object>(i)); };
    auto words = Words(repository);
    auto role = words.make<kr::description_logic::semantics::Denotation<kr::description_logic::RoleTag>>(size);
    auto concept_ = words.make<kr::description_logic::semantics::Denotation<kr::description_logic::ConceptTag>>(size);
    role.get(urd::index<tyr::formalism::Object>(0)).set(1);
    role.get(urd::index<tyr::formalism::Object>(1)).set(size - 1);
    role.get(urd::index<tyr::formalism::Object>(2)).set(1);
    role.get(urd::index<tyr::formalism::Object>(2)).set(size - 1);
    role.get(urd::index<tyr::formalism::Object>(3)).set(2);
    concept_.get().set(1);
    auto role_delta = kr::description_logic::semantics::incremental::DenotationDelta<kr::description_logic::RoleTag>();
    auto concept_delta = kr::description_logic::semantics::incremental::DenotationDelta<kr::description_logic::ConceptTag>();
    auto restricted = kr::description_logic::semantics::incremental::detail::DenotationState<kr::description_logic::RoleTag>();
    auto existential = kr::description_logic::semantics::incremental::detail::DenotationState<kr::description_logic::ConceptTag>();
    auto workspace = kr::description_logic::semantics::incremental::detail::SetOperationWorkspace();
    workspace.initialize(size, words.storage.records(), words.repository);
    const auto role_view = urd::resolve(role, words.repository);
    const auto concept_view = urd::resolve(concept_, words.repository);
    kr::description_logic::semantics::incremental::detail::initialize_set(kr::description_logic::RestrictionTag {},
                                                           restricted,
                                                           role_view,
                                                           role_delta,
                                                           concept_view,
                                                           concept_delta,
                                                           workspace);
    kr::description_logic::semantics::incremental::detail::initialize_set(kr::description_logic::ExistentialQuantificationTag {},
                                                           existential,
                                                           role_view,
                                                           role_delta,
                                                           concept_view,
                                                           concept_delta,
                                                           workspace);

    role.get(urd::index<tyr::formalism::Object>(0)).reset(1);
    role.get(urd::index<tyr::formalism::Object>(0)).set(size - 1);
    role_delta.removed.emplace_back(object(0), object(1));
    role_delta.added.emplace_back(object(0), object(size - 1));
    concept_.get().reset(1);
    concept_.get().set(size - 1);
    concept_delta.removed.push_back(object(1));
    concept_delta.added.push_back(object(size - 1));
    kr::description_logic::semantics::incremental::detail::update_set(kr::description_logic::RestrictionTag {}, restricted, role_view, role_delta, concept_view, concept_delta, workspace);
    kr::description_logic::semantics::incremental::detail::update_set(kr::description_logic::ExistentialQuantificationTag {},
                                                       existential,
                                                       role_view,
                                                       role_delta,
                                                       concept_view,
                                                       concept_delta,
                                                       workspace);
    for (ygg::uint_t source = 0; source < size; ++source)
    {
        EXPECT_EQ(existential.result(words.repository).value().test(source), source < 3);
        for (ygg::uint_t target = 0; target < size; ++target)
            EXPECT_EQ(restricted.result(words.repository).value(urd::index<tyr::formalism::Object>(source)).test(target), source < 3 && target == size - 1);
    }
    EXPECT_EQ(restricted.delta().added.size(), 3);
    EXPECT_EQ(restricted.delta().removed.size(), 2);
    EXPECT_TRUE(std::ranges::equal(existential.delta().added, std::vector { object(1) }));
    EXPECT_TRUE(existential.delta().removed.empty());
}

TEST(RunirIncrementalSetOperations, InverseAndComplementPreservePaddingAcrossWordBoundaries)
{
    constexpr auto size = static_cast<ygg::uint_t>(urd::bitset_span<const ygg::uint_t>::Digits + 3);
    auto repository = std::make_shared<tyr::formalism::Repository>();
    for (ygg::uint_t i = 0; i < size; ++i)
    {
        auto data = urd::data<tyr::formalism::Object>("o" + std::to_string(i));
        (void) repository->insert(data);
    }
    const auto object = [&](ygg::uint_t index) { return repository->view(urd::index<tyr::formalism::Object>(index)); };
    auto words = Words(repository);
    auto role = words.make<kr::description_logic::semantics::Denotation<kr::description_logic::RoleTag>>(size);
    role.get(urd::index<tyr::formalism::Object>(0)).set(size - 1);
    role.get(urd::index<tyr::formalism::Object>(size - 1)).set(1);
    auto inverse = kr::description_logic::semantics::incremental::detail::DenotationState<kr::description_logic::RoleTag>();
    auto complement = kr::description_logic::semantics::incremental::detail::DenotationState<kr::description_logic::RoleTag>();
    auto delta = kr::description_logic::semantics::incremental::DenotationDelta<kr::description_logic::RoleTag>();
    auto workspace = kr::description_logic::semantics::incremental::detail::SetOperationWorkspace();
    workspace.initialize(size, words.storage.records(), words.repository);
    const auto view = urd::resolve(role, words.repository);
    kr::description_logic::semantics::incremental::detail::initialize_set(kr::description_logic::InverseTag {}, inverse, view, delta, workspace);
    kr::description_logic::semantics::incremental::detail::initialize_set(kr::description_logic::ComplementTag {}, complement, view, delta, workspace);
    for (const auto* output : { &inverse, &complement })
    {
        EXPECT_TRUE(output->delta().empty());
        EXPECT_EQ(output->delta().added.capacity(), 0);
        EXPECT_EQ(output->delta().removed.capacity(), 0);
    }
    role.get(urd::index<tyr::formalism::Object>(0)).reset(size - 1);
    role.get(urd::index<tyr::formalism::Object>(size - 2)).set(size - 1);
    delta.removed.emplace_back(object(0), object(size - 1));
    delta.added.emplace_back(object(size - 2), object(size - 1));
    kr::description_logic::semantics::incremental::detail::update_set(kr::description_logic::InverseTag {}, inverse, view, delta, workspace);
    kr::description_logic::semantics::incremental::detail::update_set(kr::description_logic::ComplementTag {}, complement, view, delta, workspace);
    EXPECT_EQ(inverse.size(), 2);
    EXPECT_EQ(complement.size(), static_cast<size_t>(size) * size - 2);
    ASSERT_EQ(inverse.delta().added.size(), 1);
    ASSERT_EQ(inverse.delta().removed.size(), 1);
    ASSERT_EQ(complement.delta().added.size(), 1);
    ASSERT_EQ(complement.delta().removed.size(), 1);
    EXPECT_EQ(inverse.delta().added.front(), std::pair(object(size - 1), object(size - 2)));
    EXPECT_EQ(inverse.delta().removed.front(), std::pair(object(size - 1), object(0)));
    EXPECT_EQ(complement.delta().added.front(), delta.removed.front());
    EXPECT_EQ(complement.delta().removed.front(), delta.added.front());
    const auto check_result = [&]
    {
        for (ygg::uint_t source = 0; source < size; ++source)
        {
            EXPECT_TRUE(inverse.result(words.repository).value(urd::index<tyr::formalism::Object>(source)).trailing_bits_zero());
            EXPECT_TRUE(complement.result(words.repository).value(urd::index<tyr::formalism::Object>(source)).trailing_bits_zero());
            for (ygg::uint_t target = 0; target < size; ++target)
            {
                EXPECT_EQ(inverse.result(words.repository).value(urd::index<tyr::formalism::Object>(source))[target],
                          role.get(urd::index<tyr::formalism::Object>(target))[source]);
                EXPECT_EQ(complement.result(words.repository).value(urd::index<tyr::formalism::Object>(source))[target],
                          !role.get(urd::index<tyr::formalism::Object>(source))[target]);
            }
        }
    };
    check_result();
    const auto inverse_capacity = std::pair(inverse.delta().added.capacity(), inverse.delta().removed.capacity());
    const auto complement_capacity = std::pair(complement.delta().added.capacity(), complement.delta().removed.capacity());
    role.get(urd::index<tyr::formalism::Object>(2)).set(3);
    kr::description_logic::semantics::incremental::detail::initialize_set(kr::description_logic::InverseTag {}, inverse, view, delta, workspace);
    kr::description_logic::semantics::incremental::detail::initialize_set(kr::description_logic::ComplementTag {}, complement, view, delta, workspace);
    EXPECT_TRUE(inverse.delta().empty());
    EXPECT_TRUE(complement.delta().empty());
    EXPECT_EQ(std::pair(inverse.delta().added.capacity(), inverse.delta().removed.capacity()), inverse_capacity);
    EXPECT_EQ(std::pair(complement.delta().added.capacity(), complement.delta().removed.capacity()), complement_capacity);
    EXPECT_EQ(inverse.size(), 3);
    EXPECT_EQ(complement.size(), static_cast<size_t>(size) * size - 3);
    check_result();
}

}  // namespace
}  // namespace runir::tests
