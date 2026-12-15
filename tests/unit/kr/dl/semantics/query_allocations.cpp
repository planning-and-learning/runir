// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "incremental_root_evaluators.hpp"
#include "planning_fixtures.hpp"
#include "runir/kr/dl/syntax/datas.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/semantics/evaluation.hpp"
#include "runir/kr/dl/semantics/state_evaluation_context.hpp"

#include <array>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <gtest/gtest.h>
#include <limits>
#include <new>
#include <runir/kr/relational/semantics/incremental/projection.hpp>
#include <runir/kr/relational/syntax/query_repository.hpp>
#include <runir/kr/dl/syntax/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/incremental/delta.hpp>
#include "runir/kr/dl/semantics/incremental/evaluation_detail.hpp"
#include <runir/kr/dl/semantics/incremental/evaluation.hpp>
#include "runir/kr/policy/semantics/program_executor_detail.hpp"
#include <runir/kr/features/dl/syntax/parser.hpp>
#include <runir/kr/policy/semantics/program_executor.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/task_context.hpp>
#include <string>
#include <tuple>
#include <tyr/planning/successors/successor_generator.hpp>
#include <urd/elements/copy.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/values/unordered_flat_set.hpp>
#include <urd/store.hpp>
#include <urd/testing/allocations.hpp>
#include <utility>
#include <variant>
#include <vector>
#include <yggdrasil/formalism/copy.hpp>

// This executable links urd::count_allocations, which replaces the C++ allocation functions only. That covers the
// default std/GTL allocators and urd's containers, including aligned allocations. It does not intercept direct
// malloc/free calls, including Cista column/plan storage. Counting is restricted to the evaluating thread and excludes
// GTest, setup, warmup, and destruction of the retained evaluation objects.

namespace runir::tests
{
using ObjectIndex = urd::index<tyr::formalism::Object>;

TEST(RunirQueries, QueryResultResetReusesCistaSchemaAndRowCapacity)
{
    using ColumnIndex = urd::index<ygg::Column>;
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/dl/query";
    const auto search = make_ground_context(directory / "domain.pddl", directory / "task.pddl");
    auto denotations = kr::dl::semantics::DenotationRepository(search->task->repository());
    auto& repository = denotations.relation_repository();
    auto dl_builder = kr::dl::semantics::Builder();
    const auto columns = std::array { ygg::ColumnLayout { ColumnIndex(0), ygg::type_id<urd::index<tyr::formalism::Object>> },
                                      ygg::ColumnLayout { ColumnIndex(1), ygg::type_id<urd::index<tyr::formalism::Object>> } };
    const auto renamed = std::array { ygg::ColumnLayout { ColumnIndex(2), ygg::type_id<urd::index<tyr::formalism::Object>> },
                                      ygg::ColumnLayout { ColumnIndex(3), ygg::type_id<urd::index<tyr::formalism::Object>> } };
    auto relations = ygg::FreeScratchRelations();
    auto result = relations.draw(columns);
    for (ygg::uint_t i = 0; i < 32; ++i)
        result->insert(std::array<ygg::Value, 2> { ygg::encode_value<ygg::uint_t>(i), ygg::encode_value<ygg::uint_t>(static_cast<ygg::uint_t>(i + 1)) });
    const auto* slot = result.get();
    const auto stored = denotations.relation_repository().view(urd::copy(result->view(), denotations.relation_repository(), dl_builder.relations()));
    const auto* stored_schema_buffer = stored.columns().data();
    const auto* stored_row_buffer = stored.row(0).values().data();
    const auto* stored_row_indices = stored.rows().base().data();
    result = {};

    bool reused = true;
    const urd::testing::Counted measured;
    for (size_t repeat = 0; repeat < 1000; ++repeat)
    {
        denotations.reset();
        reused &= repository.template size<ygg::Relation<ygg::Schema>>() == 0;
        // A scratch relation of the same arity is drawn again: its repository's and its records' buffers kept.
        auto next = relations.draw(repeat % 2 ? renamed : columns);
        reused &= next.get() == slot;
        for (ygg::uint_t i = 0; i < 32; ++i)
            next->insert(std::array<ygg::Value, 2> { ygg::encode_value<ygg::uint_t>(i), ygg::encode_value<ygg::uint_t>(static_cast<ygg::uint_t>(i + 1)) });
        const auto value = denotations.relation_repository().view(urd::copy(next->view(), denotations.relation_repository(), dl_builder.relations()));
        reused &= value.columns().data() == stored_schema_buffer;
        reused &= value.row(0).values().data() == stored_row_buffer;
        reused &= value.rows().base().data() == stored_row_indices;
    }
    const auto counts = urd::testing::counts();
    EXPECT_TRUE(reused);
    EXPECT_EQ(counts.allocations, 0);
    EXPECT_EQ(counts.deallocations, 0);
}

TEST(RunirQueries, LargeWarmedQueryResultTablesResetWithoutAllocations)
{
    using ColumnIndex = urd::index<ygg::Column>;
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/dl/query";
    const auto search = make_ground_context(directory / "domain.pddl", directory / "task.pddl");
    auto denotations = kr::dl::semantics::DenotationRepository(search->task->repository());
    auto& repository = denotations.relation_repository();
    auto dl_builder = kr::dl::semantics::Builder();
    const auto columns = std::array { ygg::ColumnLayout { ColumnIndex(0), ygg::type_id<urd::index<tyr::formalism::Object>> },
                                      ygg::ColumnLayout { ColumnIndex(1), ygg::type_id<urd::index<tyr::formalism::Object>> } };
    const auto aliases = std::array { ygg::ColumnLayout { ColumnIndex(100), ygg::type_id<urd::index<tyr::formalism::Object>> },
                                      ygg::ColumnLayout { ColumnIndex(101), ygg::type_id<urd::index<tyr::formalism::Object>> } };
    auto relations = ygg::FreeScratchRelations();
    bool valid = true;
    const auto cycle = [&](size_t generation)
    {
        denotations.reset();
        valid &= repository.template size<ygg::Relation<ygg::Schema>>() == 0;
        for (ygg::uint_t i = 0; i < 512; ++i)
        {
            const auto object = ObjectIndex(static_cast<ygg::uint_t>(i + generation * 512));
            auto owner = relations.draw(columns);
            owner->insert(
                std::array<ygg::Value, 2> { ygg::encode_value<ygg::uint_t>(object.value), ygg::encode_value<ygg::uint_t>(static_cast<ygg::uint_t>(1)) });
            owner->insert(
                std::array<ygg::Value, 2> { ygg::encode_value<ygg::uint_t>(object.value), ygg::encode_value<ygg::uint_t>(static_cast<ygg::uint_t>(2)) });
            const auto value = denotations.relation_repository().view(urd::copy(owner->view(), denotations.relation_repository(), dl_builder.relations()));
            const auto alias = kr::dl::semantics::rename(denotations, value, aliases, dl_builder);
            valid &= value.rows().size() == 2 && alias.rows().size() == 2 && ObjectIndex(ygg::decode_value<ygg::uint_t>(value.row(0).value(0))) == object;
            valid &= std::ranges::equal(value.rows(), alias.rows());
            auto duplicate = relations.draw(columns);
            duplicate->insert(
                std::array<ygg::Value, 2> { ygg::encode_value<ygg::uint_t>(object.value), ygg::encode_value<ygg::uint_t>(static_cast<ygg::uint_t>(2)) });
            duplicate->insert(
                std::array<ygg::Value, 2> { ygg::encode_value<ygg::uint_t>(object.value), ygg::encode_value<ygg::uint_t>(static_cast<ygg::uint_t>(1)) });
            valid &= denotations.relation_repository().view(urd::copy(duplicate->view(), denotations.relation_repository(), dl_builder.relations())) == value;
            valid &= kr::dl::semantics::rename(denotations, value, aliases, dl_builder) == alias;
        }
        valid &= repository.template size<ygg::Relation<ygg::Schema>>() == 1024;
    };
    for (size_t repeat = 0; repeat < 8; ++repeat)
        cycle(repeat);

    const urd::testing::Counted measured;
    for (size_t repeat = 0; repeat < 100; ++repeat)
        cycle(repeat);
    const auto counts = urd::testing::counts();
    EXPECT_TRUE(valid);
    EXPECT_EQ(counts.allocations, 0);
    EXPECT_EQ(counts.deallocations, 0);
}

namespace
{
}  // namespace

}  // namespace runir::tests
