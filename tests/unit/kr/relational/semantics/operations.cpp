// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "tyr/formalism/relational/operations.hpp"

#include "kr/relational/query_helpers.hpp"
#include "runir/kr/relational/semantics/relation_view.hpp"

#include <array>
#include <gtest/gtest.h>
#include <initializer_list>
#include <ranges>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>

namespace runir::tests
{
using ColumnIndex = urd::index<ygg::Column>;

static_assert(!std::is_copy_constructible_v<Relation>);
static_assert(std::is_move_constructible_v<Relation>);
static_assert(!ygg::RelationViewConcept<Relation, ygg::Schema>);
static_assert(ygg::RelationViewConcept<ygg::FreeRelationBuilderView, ygg::Schema>);

static_assert(!std::same_as<ColumnIndex, ygg::uint_t>);
static_assert(!std::is_convertible_v<ygg::uint_t, ColumnIndex> && !std::is_convertible_v<ColumnIndex, ygg::uint_t>);
static_assert(sizeof(ColumnIndex) == sizeof(ygg::uint_t));
static_assert(std::is_trivially_copyable_v<ColumnIndex>);

static_assert(std::same_as<decltype(std::declval<const Relation&>().columns()), std::span<const ygg::ColumnLayout>>);
static_assert(std::same_as<decltype(urd::data<kr::relational::ProjectionPlan>::output_columns), urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat>>);
static_assert(std::same_as<decltype(urd::data<kr::relational::JoinPlan>::output_columns), urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat>>);

namespace
{

using Layouts = urd::Store<urd::sequence<ygg::ColumnLayout>>;

/// Columns of type T labeled `labels`.
template<ygg::ColumnValueType T = ygg::uint_t>
Layouts columns_of(std::span<const ColumnIndex> labels)
{
    Layouts columns;
    for (const auto label : labels)
        columns.push_back({ label, ygg::type_id<T> });
    return columns;
}

template<ygg::ColumnValueType T = ygg::uint_t>
Layouts columns_of(std::initializer_list<ColumnIndex> labels)
{ return columns_of<T>(std::span<const ColumnIndex>(labels)); }

/// uint_t columns labeled `labels`.
Layouts cols(std::initializer_list<ColumnIndex> labels) { return columns_of(labels); }

// The projection with a plan built from its inputs' columns, into a new output of the plan's columns.
template<typename V>
Relation projected(const V& input, std::initializer_list<ColumnIndex> labels)
{
    const auto plan = kr::relational::make_projection_plan(input.columns(), std::span<const ColumnIndex>(labels));
    Relation out(plan.output_columns);
    kr::relational::Workspace workspace;
    kr::relational::project(input, plan, out, workspace);
    return out;
}

template<typename T = ygg::uint_t, typename... Args>
auto cells(Args... values)
{ return std::array<ygg::Value, sizeof...(Args)> { ygg::encode_value(T(values))... }; }

template<typename T>
auto packed(std::span<const T> values)
{
    urd::Store<urd::sequence<ygg::Value>> result(values.size());
    for (size_t i = 0; i < values.size(); ++i)
        result[i] = ygg::encode_value(values[i]);
    return result;
}

template<typename T = ygg::uint_t>
void expect_relation(const Relation& relation,
                     std::initializer_list<ColumnIndex> columns,
                     std::initializer_list<std::initializer_list<std::type_identity_t<T>>> rows)
{
    urd::Store<urd::sequence<ColumnIndex>> labels;
    for (const auto column : relation.columns())
        labels.push_back(column.label);
    EXPECT_EQ(labels, urd::Store<urd::sequence<ColumnIndex>>(columns));
    ASSERT_EQ(relation.size(), rows.size());
    for (const auto row : rows)
        EXPECT_TRUE(relation.contains(packed(std::span<const T>(row.begin(), row.size()))));
}

}  // namespace

TEST(YggdrasilTests, RelationalRelationColumnsAreValidatedAndOwned)
{
    auto labels = cols({ ColumnIndex(4), ColumnIndex(9) });
    Relation relation(labels);
    labels[0].label = ColumnIndex(8);
    EXPECT_EQ(relation.columns()[0].label, ColumnIndex(4));
    EXPECT_EQ(relation.columns().size(), 2);
    EXPECT_TRUE(Relation().columns().empty());
    EXPECT_NE(std::ranges::data(relation.columns()), std::ranges::data(labels));
    const auto duplicates = cols({ ColumnIndex(4), ColumnIndex(4) });
    EXPECT_THROW((Relation(duplicates)), std::invalid_argument);
    const auto* storage = relation.columns().data();
    EXPECT_THROW(relation.initialize(duplicates), std::invalid_argument);
    EXPECT_THROW(relation.rename(duplicates), std::invalid_argument);
    EXPECT_EQ(relation.columns().data(), storage);
    EXPECT_EQ(relation.columns()[1].label, ColumnIndex(9));
    const auto invalid = Layouts { { ColumnIndex(1), static_cast<ygg::TypeId>(std::variant_size_v<ygg::ColumnValue>) } };
    EXPECT_THROW((Relation(invalid)), std::invalid_argument);
}

/// A relation's columns are an interned record of its rows' repository: the same columns, the same record.
TEST(YggdrasilTests, RelationalRelationInitializationRetainsColumnStorageForSelfSubviews)
{
    Relation relation(cols({ ColumnIndex(1), ColumnIndex(2), ColumnIndex(3), ColumnIndex(4) }));
    const auto* storage = relation.columns().data();
    relation.initialize(relation.columns());
    EXPECT_EQ(relation.columns().data(), storage);
    EXPECT_EQ(relation.columns().size(), 4);
    relation.initialize(relation.columns().first(2));
    EXPECT_EQ(relation.columns()[0].label, ColumnIndex(1));
    EXPECT_EQ(relation.columns()[1].label, ColumnIndex(2));
    EXPECT_EQ(relation.columns().size(), 2);
    relation.initialize({});
    EXPECT_TRUE(relation.columns().empty());
    relation.initialize(cols({ ColumnIndex(5), ColumnIndex(6), ColumnIndex(7), ColumnIndex(8) }));
    EXPECT_EQ(relation.columns()[3].label, ColumnIndex(8));
}

TEST(YggdrasilTests, RelationalRelationRenamePreservesRowsAndStorage)
{
    Relation relation { cols({ ColumnIndex(1), ColumnIndex(2) }) };
    relation.insert(cells(10, 20));
    relation.insert(cells(30, 40));
    const auto first_row = record_of(borrow(relation).row(0));
    const auto second_row = record_of(borrow(relation).row(1));
    const auto memory = relation.memory_usage();
    {
        const auto labels = cols({ ColumnIndex(4), ColumnIndex(9) });
        relation.rename(labels);
        relation.rename(labels);
    }
    relation.rename(relation.columns());
    expect_relation(relation, { ColumnIndex(4), ColumnIndex(9) }, { { 10, 20 }, { 30, 40 } });
    EXPECT_EQ(record_of(borrow(relation).row(0)), first_row);
    EXPECT_EQ(record_of(borrow(relation).row(1)), second_row);
    EXPECT_EQ(relation.memory_usage(), memory);
    EXPECT_EQ(relation.insert(cells(10, 20)), 0);

    const auto wrong_arity = cols({ ColumnIndex(4) });
    EXPECT_THROW(relation.rename(wrong_arity), std::invalid_argument);
    expect_relation(relation, { ColumnIndex(4), ColumnIndex(9) }, { { 10, 20 }, { 30, 40 } });
    EXPECT_EQ(record_of(borrow(relation).row(0)), first_row);
    EXPECT_EQ(record_of(borrow(relation).row(1)), second_row);

    Relation nullary;
    nullary.rename({});
    EXPECT_TRUE(nullary.empty());
    nullary.insert(cells());
    nullary.rename(nullary.columns());
    expect_relation(nullary, {}, { {} });
}

TEST(YggdrasilTests, RelationalRelationMaintainsSetAndSchemaInvariants)
{
    Relation relation(cols({ ColumnIndex(4), ColumnIndex(9) }));
    EXPECT_EQ(relation.columns().size(), 2);
    EXPECT_TRUE(relation.empty());
    EXPECT_EQ(relation.insert(cells(1, 2)), 0);
    EXPECT_EQ(relation.insert(cells(1, 2)), 0);
    EXPECT_EQ(relation.insert(cells(3, 4)), 1);
    EXPECT_EQ(relation.size(), 2);
    EXPECT_EQ(ygg::decode_value<ygg::uint_t>(value_of(borrow(relation).row(1), 0)), 3);
    EXPECT_FALSE(relation.contains(cells(1, 4)));
    EXPECT_THROW(relation.insert(cells(1)), std::invalid_argument);
    EXPECT_FALSE(relation.contains(cells(1)));  // not one value per column: in no row
    EXPECT_THROW((Relation(cols({ ColumnIndex(4), ColumnIndex(4) }))), std::invalid_argument);
    const auto view = borrow(relation);
    EXPECT_EQ(view.columns()[1].label, ColumnIndex(9));
    EXPECT_TRUE(view.contains(cells(3, 4)));
    relation.clear();
    expect_relation(relation, { ColumnIndex(4), ColumnIndex(9) }, {});
    EXPECT_EQ(relation.insert(cells(5, 6)), 0);
}

TEST(YggdrasilTests, RelationalBuilderViewsShareSchemasAndObserveRefills)
{
    ygg::FreeRelationRepository repository;
    Relation relation { cols({ ColumnIndex(1), ColumnIndex(2) }) };
    relation.insert(cells(7, 8));
    const auto view = relation.view();
    const auto copy = view;
    EXPECT_EQ(view.columns().data(), relation.columns().data());
    EXPECT_EQ(copy.columns().data(), relation.columns().data());
    const auto first_row = record_of(view.row(0));
    const auto labels = cols({ ColumnIndex(3), ColumnIndex(4) });
    relation.rename(labels);
    EXPECT_EQ(view.columns()[1].label, ColumnIndex(4));
    EXPECT_EQ(copy.columns()[0].label, ColumnIndex(3));
    EXPECT_EQ(record_of(view.row(0)), first_row);
    relation.clear();
    EXPECT_TRUE(view.rows().empty());
    relation.insert(cells(9, 10));
    EXPECT_TRUE(copy.contains(cells(9, 10)));
    expect_relation(projected(view, { ColumnIndex(4), ColumnIndex(3) }), { ColumnIndex(4), ColumnIndex(3) }, { { 10, 9 } });
}

TEST(YggdrasilTests, RelationalRelationReinitializationRetainsCompatibleStorage)
{
    Relation relation { cols({ ColumnIndex(1), ColumnIndex(2) }) };
    relation.insert(cells(3, 4));
    const auto memory = relation.memory_usage();
    EXPECT_THROW(relation.initialize(cols({ ColumnIndex(5), ColumnIndex(5) })), std::invalid_argument);
    expect_relation(relation, { ColumnIndex(1), ColumnIndex(2) }, { { 3, 4 } });
    relation.initialize(relation.columns());
    EXPECT_EQ(relation.memory_usage(), memory);
    expect_relation(relation, { ColumnIndex(1), ColumnIndex(2) }, {});
    relation.insert(cells(3, 4));
    const auto validated = cols({ ColumnIndex(5), ColumnIndex(6) });
    relation.initialize(validated);
    EXPECT_EQ(relation.memory_usage(), memory);
    expect_relation(relation, { ColumnIndex(5), ColumnIndex(6) }, {});
    relation.initialize(cols({ ColumnIndex(7) }));
    relation.insert(cells(9));
    expect_relation(relation, { ColumnIndex(7) }, { { 9 } });
    relation.initialize({});
    relation.insert(cells());
    expect_relation(relation, {}, { {} });
}

template<typename R>
concept CanInsertTypedRow = requires(Relation& relation, const R& row) { relation.insert(row); };

static_assert(CanInsertTypedRow<std::span<const ygg::Value>>);
static_assert(!CanInsertTypedRow<std::span<const ygg::uint_t>>);

template<typename V, typename R>
concept CanQueryTypedRow = requires(const V& view, const R& row) {
    { view.contains(row) } -> std::same_as<bool>;
};

using TypedRelationRepository = ygg::FreeRelationRepository;
using TypedBuilderView = urd::borrowed_view<ygg::Relation<ygg::Schema>, TypedRelationRepository, ygg::FreeRelationBuilder>;
using TypedDataView = urd::borrowed_view<ygg::Relation<ygg::Schema>, TypedRelationRepository>;
using TypedIndexView = urd::index_view<ygg::Relation<ygg::Schema>, TypedRelationRepository>;
static_assert(CanQueryTypedRow<TypedBuilderView, std::span<const ygg::Value>>);
static_assert(CanQueryTypedRow<TypedDataView, std::span<const ygg::Value>>);
static_assert(CanQueryTypedRow<TypedIndexView, std::span<const ygg::Value>>);
static_assert(!CanQueryTypedRow<TypedBuilderView, std::span<const ygg::uint_t>>);
static_assert(!CanQueryTypedRow<TypedDataView, std::span<const ygg::uint_t>>);
static_assert(!CanQueryTypedRow<TypedIndexView, std::span<const ygg::uint_t>>);

TEST(YggdrasilTests, RelationalRelationInsertsTypedTuplesAndCanonicalBytesWithoutStaging)
{
    const auto values = std::array { ygg::encode_value(ygg::uint_t { 2 }), ygg::encode_value(ygg::uint_t { 5 }), ygg::encode_value(ygg::uint_t { 7 }) };
    auto relation = Relation(columns_of<ygg::uint_t>({ ColumnIndex(0), ColumnIndex(1), ColumnIndex(2) }));
    EXPECT_EQ(relation.insert(values), 0);
    const auto encoded = borrow(relation).row(0);
    EXPECT_EQ(relation.insert(values_of(encoded)), 0);
    EXPECT_EQ(relation.size(), 1);
    EXPECT_TRUE(relation.contains(values));
    EXPECT_TRUE(relation.contains(values_of(encoded)));
    for (size_t c = 0; c < values.size(); ++c)
        EXPECT_EQ(value_of(borrow(relation).row(0), c), values[c]);
}

TEST(YggdrasilTests, RelationalRelationViewsQueryTypedRowsWithinTheirOwnRows)
{
    ygg::FreeRelationRepository repository;
    auto relation = Relation(columns_of<ygg::uint_t>({ ColumnIndex(0), ColumnIndex(1), ColumnIndex(2) }));
    const auto values = std::array { ygg::encode_value(ygg::uint_t { 2 }), ygg::encode_value(ygg::uint_t { 5 }), ygg::encode_value(ygg::uint_t { 7 }) };
    relation.insert(values);
    const auto encoded = borrow(relation).row(0);
    const auto indexed = runir::tests::ops::intern(repository, relation).first;
    const auto data_view = urd::resolve(*repository[indexed.index()], repository);
    const auto builder_view = relation.view();
    auto other = Relation(columns_of<ygg::uint_t>({ ColumnIndex(0), ColumnIndex(1), ColumnIndex(2) }));
    const auto other_row = std::array { ygg::encode_value(ygg::uint_t { 2 }), ygg::encode_value(ygg::uint_t { 5 }), ygg::encode_value(ygg::uint_t { 6 }) };
    other.insert(other_row);
    const auto other_indexed = runir::tests::ops::intern(repository, other).first;
    ASSERT_TRUE(other_indexed.contains(other_row));
    const auto missing = std::array { ygg::encode_value(ygg::uint_t { 2 }), ygg::encode_value(ygg::uint_t { 5 }), ygg::encode_value(ygg::uint_t { 4 }) };
    const auto verify = [&](const auto& view)
    {
        EXPECT_TRUE(view.contains(values));
        EXPECT_TRUE(view.contains(values_of(encoded)));
        EXPECT_FALSE(view.contains(other_row));
        EXPECT_FALSE(view.contains(missing));
        EXPECT_FALSE(view.contains(std::array { ygg::encode_value(ygg::uint_t { 2 }), ygg::encode_value(ygg::uint_t { 5 }) }));  // not one value per column
    };
    verify(builder_view);
    verify(data_view);
    verify(indexed);
}

TEST(YggdrasilTests, RelationalRelationViewsQueryEmptyTypedRows)
{
    ygg::FreeRelationRepository repository;
    auto relation = Relation();
    const auto row = std::array<ygg::Value, 0> {};
    const auto empty = runir::tests::ops::intern(repository, relation).first;
    EXPECT_FALSE(relation.view().contains(row));
    EXPECT_FALSE(urd::resolve(*repository[empty.index()], repository).contains(row));
    EXPECT_FALSE(empty.contains(row));
    relation.insert(row);
    const auto unit = runir::tests::ops::intern(repository, relation).first;
    EXPECT_TRUE(relation.view().contains(row));
    EXPECT_TRUE(urd::resolve(*repository[unit.index()], repository).contains(row));
    EXPECT_TRUE(unit.contains(row));
    EXPECT_FALSE(empty.contains(row));
}

TEST(YggdrasilTests, RelationalRelationRejectedInsertStoresNothing)
{
    auto relation = Relation(columns_of<ygg::uint_t>({ ColumnIndex(0), ColumnIndex(1) }));
    EXPECT_THROW(relation.insert(std::array { ygg::encode_value(ygg::uint_t { 2 }) }), std::invalid_argument);
    EXPECT_THROW(relation.insert(std::array { ygg::encode_value(2.0), ygg::encode_value(5.0) }), std::out_of_range);  // too wide for the columns
    EXPECT_TRUE(relation.empty());
    const auto values = std::array { ygg::encode_value(ygg::uint_t { 2 }), ygg::encode_value(ygg::uint_t { 5 }) };
    EXPECT_EQ(relation.insert(values), 0);
    EXPECT_TRUE(relation.contains(values));
}

}  // namespace runir::tests
