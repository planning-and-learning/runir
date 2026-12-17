// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/semantics/incremental/evaluation_detail.hpp"

#include <cstddef>
#include <gtest/gtest.h>
#include <random>
#include <vector>

namespace runir::tests
{
namespace
{

namespace dl = kr::description_logic;
namespace detail = kr::description_logic::semantics::incremental::detail;

using Object = dl::semantics::Object;
/// A role over `size` objects as flags by (source, target): the reference the evaluators are checked against.
using Matrix = std::vector<char>;

/// A role's relation holding the pairs of `matrix`.
void fill(ygg::FreeScratchRelation& relation, const Matrix& matrix, ygg::uint_t size)
{
    relation.clear();
    for (ygg::uint_t source = 0; source < size; ++source)
        for (ygg::uint_t target = 0; target < size; ++target)
            if (matrix[source * size + target])
                dl::semantics::insert(relation, std::pair(Object(source), Object(target)));
}

/// The change from `before` to `after`.
void fill_delta(detail::RelationDelta& delta, const Matrix& before, const Matrix& after, ygg::uint_t size)
{
    delta.clear();
    for (ygg::uint_t source = 0; source < size; ++source)
        for (ygg::uint_t target = 0; target < size; ++target)
            if (before[source * size + target] != after[source * size + target])
                dl::semantics::insert(after[source * size + target] ? *delta.added : *delta.removed, std::pair(Object(source), Object(target)));
}

/// The pairs of a role's relation as flags.
template<ygg::RelationViewConcept<ygg::Schema> R>
Matrix matrix_of(const R& relation, ygg::uint_t size)
{
    auto result = Matrix(std::size_t { size } * size, 0);
    dl::semantics::for_each_member<dl::RoleTag>(relation, [&](const auto& edge) { result[edge.first.value * size + edge.second.value] = 1; });
    return result;
}

void check_composition_and_closures(ygg::uint_t size)
{
    SCOPED_TRACE(size);
    const auto cells = std::size_t { size } * size;
    auto scratch = ygg::FreeScratchRelations();
    auto lhs_relation = dl::semantics::draw<dl::RoleTag>(scratch);
    auto rhs_relation = dl::semantics::draw<dl::RoleTag>(scratch);
    auto lhs_delta = detail::RelationDelta(scratch, kr::features::relation_columns(2));
    auto rhs_delta = detail::RelationDelta(scratch, kr::features::relation_columns(2));
    auto lhs = Matrix(cells, 0);
    auto rhs = Matrix(cells, 0);
    for (ygg::uint_t i = 0; i < size; ++i)
    {
        lhs[i * size + (i + 1) % size] = 1;
        rhs[i * size + (i + 2) % size] = 1;
    }
    auto previous_lhs = lhs;
    auto previous_rhs = rhs;
    auto composition = detail::DenotationState<dl::RoleTag>();
    auto transitive = detail::DenotationState<dl::RoleTag>();
    auto reflexive = detail::DenotationState<dl::RoleTag>();
    auto workspace = detail::SetOperationWorkspace();
    workspace.initialize(size, scratch);

    const auto check_result = [&](const detail::DenotationState<dl::RoleTag>& output, const Matrix& before, const Matrix& expected, bool initialized)
    {
        EXPECT_EQ(matrix_of(output.result(), size), expected);
        const auto added = matrix_of(output.delta().added->view(), size);
        const auto removed = matrix_of(output.delta().removed->view(), size);
        size_t count = 0;
        for (std::size_t position = 0; position < cells; ++position)
        {
            EXPECT_EQ(added[position] != 0, !initialized && !before[position] && expected[position]);
            EXPECT_EQ(removed[position] != 0, !initialized && before[position] && !expected[position]);
            count += expected[position] ? 1 : 0;
        }
        EXPECT_EQ(output.size(), count);
    };

    const auto check = [&](bool initialize = false)
    {
        fill(*lhs_relation, lhs, size);
        fill(*rhs_relation, rhs, size);
        fill_delta(lhs_delta, previous_lhs, lhs, size);
        fill_delta(rhs_delta, previous_rhs, rhs, size);
        const auto lhs_view = lhs_relation->view();
        const auto rhs_view = rhs_relation->view();
        const auto old_composition = initialize ? Matrix(cells, 0) : matrix_of(composition.result(), size);
        const auto old_transitive = initialize ? Matrix(cells, 0) : matrix_of(transitive.result(), size);
        const auto old_reflexive = initialize ? Matrix(cells, 0) : matrix_of(reflexive.result(), size);
        if (initialize)
        {
            detail::initialize_set(dl::CompositionTag {}, composition, lhs_view, lhs_delta, rhs_view, rhs_delta, workspace);
            detail::initialize_set(dl::TransitiveClosureTag {}, transitive, lhs_view, lhs_delta, workspace);
            detail::initialize_set(dl::ReflexiveTransitiveClosureTag {}, reflexive, lhs_view, lhs_delta, workspace);
        }
        else
        {
            for (auto* output : { &composition, &transitive, &reflexive })
                output->clear_delta();
            detail::update_set(dl::CompositionTag {}, composition, lhs_view, lhs_delta, rhs_view, rhs_delta, workspace);
            detail::update_set(dl::TransitiveClosureTag {}, transitive, lhs_view, lhs_delta, workspace);
            detail::update_set(dl::ReflexiveTransitiveClosureTag {}, reflexive, lhs_view, lhs_delta, workspace);
        }

        auto expected_composition = Matrix(cells, 0);
        auto expected_closure = lhs;
        for (ygg::uint_t source = 0; source < size; ++source)
            for (ygg::uint_t target = 0; target < size; ++target)
                for (ygg::uint_t middle = 0; middle < size; ++middle)
                    if (lhs[source * size + middle] && rhs[middle * size + target])
                        expected_composition[source * size + target] = 1;
        // Independent Floyd-Warshall reference, including nonempty paths to self.
        for (ygg::uint_t middle = 0; middle < size; ++middle)
            for (ygg::uint_t source = 0; source < size; ++source)
                for (ygg::uint_t target = 0; target < size; ++target)
                    if (expected_closure[source * size + middle] && expected_closure[middle * size + target])
                        expected_closure[source * size + target] = 1;
        check_result(composition, old_composition, expected_composition, initialize);
        check_result(transitive, old_transitive, expected_closure, initialize);
        for (ygg::uint_t object = 0; object < size; ++object)
            expected_closure[object * size + object] = 1;
        check_result(reflexive, old_reflexive, expected_closure, initialize);
        previous_lhs = lhs;
        previous_rhs = rhs;
    };
    check(true);

    const auto set = [&](Matrix& matrix, ygg::uint_t source, ygg::uint_t target, bool present) { matrix[source * size + target] = present ? 1 : 0; };
    if (size >= 5)
    {
        // Repeated changed middle objects must be discovered once, including simultaneous left changes.
        set(rhs, 1, 0, true);
        set(rhs, 1, 1, true);
        set(rhs, 1, size - 1, true);
        set(lhs, 0, 1, true);
        set(lhs, 2, 1, true);
        check();
        set(rhs, 1, 0, false);
        set(rhs, 1, 1, false);
        set(rhs, 2, size - 1, true);
        set(lhs, 0, 1, false);
        check();

        SCOPED_TRACE("directed SCC splits, merges, and a clean suffix");
        lhs.assign(cells, 0);
        set(lhs, 0, 1, true);
        set(lhs, 1, 2, true);
        set(lhs, 2, 1, true);
        set(lhs, 2, 3, true);
        set(lhs, 3, size - 1, true);
        check();

        // The surviving cycle must not preserve reachability from the disconnected source.
        set(lhs, 0, 1, false);
        check();
        set(lhs, 0, 1, true);
        check();

        // Split and merge the cycle while the downstream suffix stays clean.
        set(lhs, 2, 1, false);
        check();
        set(lhs, 2, 1, true);
        check();

        // Merge the suffix into the cycle, then split it back out.
        set(lhs, size - 1, 1, true);
        check();
        set(lhs, size - 1, 1, false);
        check();
        check();
    }

    auto random = std::mt19937(1009);
    for (size_t iteration = 0; iteration < 200; ++iteration)
    {
        SCOPED_TRACE(iteration);
        const auto saved_lhs = lhs;
        const auto saved_rhs = rhs;
        for (size_t change = 0; change < 20; ++change)
        {
            const auto source = static_cast<ygg::uint_t>(random() % size);
            const auto target = static_cast<ygg::uint_t>(random() % size);
            set(random() % 2 == 0 ? lhs : rhs, source, target, random() % 5 == 0);
        }
        if (iteration % 23 == 0)
            lhs.assign(cells, 0);
        if (iteration % 29 == 0)
            for (ygg::uint_t object = 0; object < size; ++object)
                set(lhs, object, (object + 1) % size, true);
        check();
        check();  // No changes must clear previous output deltas.
        if (iteration % 3 == 0)
        {
            lhs = saved_lhs;
            rhs = saved_rhs;
            check();
        }
    }
}

TEST(RunirIncrementalSetOperations, CompositionAndClosuresMatchFreshResultsAndExactDeltas)
{
    check_composition_and_closures(1);
    check_composition_and_closures(10);
    check_composition_and_closures(67);
}

TEST(RunirIncrementalSetOperations, RestrictionBatchesConceptChangesWithChangedRoleRows)
{
    constexpr auto size = ygg::uint_t { 67 };
    auto scratch = ygg::FreeScratchRelations();
    auto role = dl::semantics::draw<dl::RoleTag>(scratch);
    auto concept_ = dl::semantics::draw<dl::ConceptTag>(scratch);
    for (const auto& [source, target] : { std::pair { 0U, 1U }, { 1U, size - 1 }, { 2U, 1U }, { 2U, size - 1 }, { 3U, 2U } })
        dl::semantics::insert(*role, std::pair(Object(source), Object(target)));
    dl::semantics::insert(*concept_, Object(1));
    auto role_delta = detail::RelationDelta(scratch, kr::features::relation_columns(2));
    auto concept_delta = detail::RelationDelta(scratch, kr::features::relation_columns(1));
    auto restricted = detail::DenotationState<dl::RoleTag>();
    auto existential = detail::DenotationState<dl::ConceptTag>();
    auto workspace = detail::SetOperationWorkspace();
    workspace.initialize(size, scratch);
    detail::initialize_set(dl::RestrictionTag {}, restricted, role->view(), role_delta, concept_->view(), concept_delta, workspace);
    detail::initialize_set(dl::ExistentialQuantificationTag {}, existential, role->view(), role_delta, concept_->view(), concept_delta, workspace);

    dl::semantics::erase(*role, std::pair(Object(0), Object(1)));
    dl::semantics::insert(*role, std::pair(Object(0), Object(size - 1)));
    dl::semantics::insert(*role_delta.removed, std::pair(Object(0), Object(1)));
    dl::semantics::insert(*role_delta.added, std::pair(Object(0), Object(size - 1)));
    dl::semantics::erase(*concept_, Object(1));
    dl::semantics::insert(*concept_, Object(size - 1));
    dl::semantics::insert(*concept_delta.removed, Object(1));
    dl::semantics::insert(*concept_delta.added, Object(size - 1));
    restricted.clear_delta();
    existential.clear_delta();
    detail::update_set(dl::RestrictionTag {}, restricted, role->view(), role_delta, concept_->view(), concept_delta, workspace);
    detail::update_set(dl::ExistentialQuantificationTag {}, existential, role->view(), role_delta, concept_->view(), concept_delta, workspace);
    for (ygg::uint_t source = 0; source < size; ++source)
    {
        EXPECT_EQ(existential.contains(Object(source)), source < 3);
        for (ygg::uint_t target = 0; target < size; ++target)
            EXPECT_EQ(restricted.contains(std::pair(Object(source), Object(target))), source < 3 && target == size - 1);
    }
    EXPECT_EQ(std::ranges::size(restricted.delta().added->view().rows()), 3);
    EXPECT_EQ(std::ranges::size(restricted.delta().removed->view().rows()), 2);
    EXPECT_EQ(std::ranges::size(existential.delta().added->view().rows()), 1);
    EXPECT_TRUE(dl::semantics::contains(existential.delta().added->view(), Object(1)));
    EXPECT_TRUE(std::ranges::empty(existential.delta().removed->view().rows()));
}

}  // namespace
}  // namespace runir::tests
