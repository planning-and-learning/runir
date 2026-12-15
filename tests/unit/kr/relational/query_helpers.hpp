// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef YGG_TESTS_UNIT_DATABASE_QUERY_HELPERS_HPP_
#define YGG_TESTS_UNIT_DATABASE_QUERY_HELPERS_HPP_

#include <algorithm>
#include <array>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <optional>
#include <ranges>
#include <runir/kr/relational/semantics/distance.hpp>
#include <runir/kr/relational/semantics/operations.hpp>
#include <runir/kr/relational/semantics/relation_view.hpp>
#include <runir/kr/relational/syntax/query.hpp>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <urd/repr/maps/unordered_flat_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <yggdrasil/formalism/builder_impl.hpp>  // the tests' own storage, RelationRecords, is no library's
#include <yggdrasil/formalism/canonicalization.hpp>
#include <yggdrasil/formalism/free_relations.hpp>
#include <yggdrasil/formalism/scratch_relation.hpp>

/// The scratch relations of the tests, and a relation drawn from them: what the tests build, read and pass as an
/// operation's output (it converts to the ygg::FreeScratchRelation it holds). Its rows are in tuple order.
namespace runir::tests
{
ygg::FreeScratchRelations& scratch();

class Relation
{
public:
    Relation() : Relation(std::span<const ygg::ColumnLayout>()) {}

    explicit Relation(std::span<const ygg::ColumnLayout> columns) : m_scratch(scratch().draw(columns)) {}

    // NOLINTNEXTLINE(google-explicit-constructor): passed where an operation takes its output
    operator ygg::FreeScratchRelation&() noexcept { return *m_scratch; }

    // NOLINTNEXTLINE(google-explicit-constructor): read where an operation checks its output against an input
    operator const ygg::FreeScratchRelation&() const noexcept { return *m_scratch; }

    [[nodiscard]] ygg::FreeScratchRelation& get() noexcept { return *m_scratch; }

    [[nodiscard]] ygg::FreeRelationBuilderView view() const { return m_scratch->view(); }

    [[nodiscard]] std::span<const ygg::ColumnLayout> columns() const { return view().columns(); }

    [[nodiscard]] size_t size() const { return view().rows().size(); }

    [[nodiscard]] size_t arity() const { return view().arity(); }

    [[nodiscard]] bool empty() const { return view().rows().empty(); }

    template<ygg::RowValues V>
    [[nodiscard]] bool contains(const V& values) const
    { return view().contains(values); }

    /// The position of the row of these values in tuple order, if it holds one.
    template<ygg::RowValues V>
    [[nodiscard]] std::optional<size_t> find(const V& values) const
    { return view().find(values); }

    /// Its position in tuple order.
    template<ygg::RowValues V>
    size_t insert(const V& values)
    { return m_scratch->insert(values).first; }

    template<ygg::RowValues V>
    bool erase(const V& values)
    { return m_scratch->erase(values); }

    void clear() { m_scratch->clear(); }

    void initialize(std::span<const ygg::ColumnLayout> columns) { m_scratch->initialize(columns); }

    void rename(std::span<const ygg::ColumnLayout> columns) { m_scratch->relation.rename(m_scratch->rows, columns); }

    [[nodiscard]] size_t memory_usage() const { return urd::memory_usage(m_scratch->relation); }

private:
    urd::handle<ygg::FreeScratchRelation> m_scratch;
};

ygg::FreeRelationBuilderView borrow(const Relation& relation);

/// A change of a relation, as a test describes one: its added and its removed rows.
struct Change
{
    Relation added;
    Relation removed;

    explicit Change(std::span<const ygg::ColumnLayout> columns) : added(columns), removed(columns) {}

    void clear()
    {
        added.clear();
        removed.clear();
    }

    /// The (added, removed) change, as views.
    [[nodiscard]] std::pair<ygg::FreeRelationBuilderView, ygg::FreeRelationBuilderView> change() const { return { added.view(), removed.view() }; }

    [[nodiscard]] size_t memory_usage() const { return added.memory_usage() + removed.memory_usage(); }
};

/// A row's values, as it is held: a row view, or a builder's row child resolved.
template<typename R>
urd::Store<urd::sequence<ygg::Value>> values_of(const R& row)
{
    return ygg::with_values(row,
                            [](const auto& values) { return urd::Store<urd::sequence<ygg::Value>>(std::ranges::begin(values), std::ranges::end(values)); });
}

/// Where a relation's row holds its values (a scratch relation's rows are row builders, held in their slots; a stored
/// row's lie packed in its slot): the row stays the same row while this stays.
template<typename R>
const void* record_of(const R& row)
{
    return urd::visit_view(row,
                           []<typename V>(const V& held) -> const void*
                           {
                               if constexpr (std::is_lvalue_reference_v<decltype(held.values())>)
                                   return &held.values();
                               else
                                   return held.values().data();
                           });
}

}  // namespace runir::tests

/// Test-only query construction on top of checkout + insert_query.
namespace runir::tests::qb
{
/// A schema whose columns all have type T (by default ygg::uint_t).
template<ygg::ColumnValueType T = ygg::uint_t>
urd::Store<urd::sequence<ygg::ColumnLayout>> columns_of(std::span<const urd::index<ygg::Column>> labels)
{
    urd::Store<urd::sequence<ygg::ColumnLayout>> columns;
    for (const auto label : labels)
        columns.push_back({ label, ygg::type_id<T> });
    return columns;
}

template<ygg::ColumnValueType T = ygg::uint_t>
urd::Store<urd::sequence<ygg::ColumnLayout>> columns_of(std::initializer_list<urd::index<ygg::Column>> labels)
{ return columns_of<T>(std::span<const urd::index<ygg::Column>>(labels)); }

kr::relational::QueryRepository repository();

kr::relational::QueryBuilder& builder();

kr::relational::QueryView<> require(const kr::relational::QueryRepository& repository, kr::relational::QueryView<> query);

kr::relational::QueryView<> input(kr::relational::QueryRepository& repository, size_t slot, std::span<const ygg::ColumnLayout> columns);

kr::relational::QueryView<> input(kr::relational::QueryRepository& repository, size_t slot, std::span<const urd::index<ygg::Column>> columns);

kr::relational::QueryView<> input(kr::relational::QueryRepository& repository, size_t slot, std::initializer_list<urd::index<ygg::Column>> columns);

kr::relational::QueryView<> empty(kr::relational::QueryRepository& repository, std::span<const ygg::ColumnLayout> columns);

kr::relational::QueryView<> empty(kr::relational::QueryRepository& repository, std::span<const urd::index<ygg::Column>> columns);

kr::relational::QueryView<> empty(kr::relational::QueryRepository& repository, std::initializer_list<urd::index<ygg::Column>> columns);

template<typename Tag>
kr::relational::QueryView<> binary(kr::relational::QueryRepository& repository, kr::relational::QueryView<> left_operand, kr::relational::QueryView<> right_operand)
{
    auto data = kr::relational::checkout<kr::relational::Query<Tag>>(builder());
    data->left_operand = require(repository, left_operand);
    data->right_operand = require(repository, right_operand);
    return kr::relational::insert_query(repository, builder(), *data);
}

kr::relational::QueryView<> join(kr::relational::QueryRepository& repository, kr::relational::QueryView<> left_operand, kr::relational::QueryView<> right_operand);

kr::relational::QueryView<> union_(kr::relational::QueryRepository& repository, kr::relational::QueryView<> left_operand, kr::relational::QueryView<> right_operand);

kr::relational::QueryView<>
difference(kr::relational::QueryRepository& repository, kr::relational::QueryView<> left_operand, kr::relational::QueryView<> right_operand);

kr::relational::QueryView<> semijoin(kr::relational::QueryRepository& repository, kr::relational::QueryView<> left_operand, kr::relational::QueryView<> right_operand);

kr::relational::QueryView<> antijoin(kr::relational::QueryRepository& repository, kr::relational::QueryView<> left_operand, kr::relational::QueryView<> right_operand);

template<typename Tag>
kr::relational::QueryView<> relabel(kr::relational::QueryRepository& repository, kr::relational::QueryView<> arg, std::span<const urd::index<ygg::Column>> labels)
{
    auto data = kr::relational::checkout<kr::relational::Query<Tag>>(builder());
    data->operand = require(repository, arg);
    data->labels.assign(labels.begin(), labels.end());
    return kr::relational::insert_query(repository, builder(), *data);
}

kr::relational::QueryView<> project(kr::relational::QueryRepository& repository, kr::relational::QueryView<> arg, std::span<const urd::index<ygg::Column>> labels);

kr::relational::QueryView<>
project(kr::relational::QueryRepository& repository, kr::relational::QueryView<> arg, std::initializer_list<urd::index<ygg::Column>> labels);

kr::relational::QueryView<> rename(kr::relational::QueryRepository& repository, kr::relational::QueryView<> arg, std::span<const urd::index<ygg::Column>> labels);

kr::relational::QueryView<>
rename(kr::relational::QueryRepository& repository, kr::relational::QueryView<> arg, std::initializer_list<urd::index<ygg::Column>> labels);

kr::relational::QueryView<>
select_equal(kr::relational::QueryRepository& repository, kr::relational::QueryView<> arg, urd::index<ygg::Column> left, urd::index<ygg::Column> right);

kr::relational::QueryView<>
select_encoded(kr::relational::QueryRepository& repository, kr::relational::QueryView<> arg, urd::index<ygg::Column> column, ygg::Value value, ygg::TypeId type);

template<ygg::ColumnValueType T>
kr::relational::QueryView<> select_value(kr::relational::QueryRepository& repository, kr::relational::QueryView<> arg, urd::index<ygg::Column> column, T value)
{
    const auto columns = columns_of(arg);
    const auto found = std::ranges::find(columns, column, &ygg::ColumnLayout::label);
    if (found == columns.end())
        throw std::out_of_range("Columns: unknown column label.");
    if (found->type != ygg::type_id<T>)
        throw std::invalid_argument("Query: constant type does not match selected column.");
    return select_encoded(repository, arg, column, ygg::encode_value(value), ygg::type_id<T>);
}

kr::relational::QueryView<> generic_join(kr::relational::QueryRepository& repository,
                                       std::span<const kr::relational::QueryView<>> inputs,
                                       std::span<const urd::index<ygg::Column>> variable_order,
                                       std::span<const urd::index<ygg::Column>> output_order = {});

kr::relational::QueryView<> generic_join(kr::relational::QueryRepository& repository,
                                       std::initializer_list<kr::relational::QueryView<>> inputs,
                                       std::initializer_list<urd::index<ygg::Column>> variable_order,
                                       std::initializer_list<urd::index<ygg::Column>> output_order = {});
}  // namespace runir::tests::qb

/// Test-only evaluation of one operation: its plan built from the inputs' columns, into a new output of the plan's
/// columns (the library takes the plan, the output and the workspace explicitly).
namespace runir::tests::ops
{
/// uint_t columns labeled `labels`.
urd::Store<urd::sequence<ygg::ColumnLayout>> cols(std::initializer_list<urd::index<ygg::Column>> labels);

/// Interns the columns and the relation of `relation` (its pool and rows set) in `repository`.
std::pair<ygg::FreeRelationView, bool>
intern_relation(ygg::FreeRelationRepository& repository, urd::data<ygg::Relation<ygg::Schema>>& relation, std::span<const ygg::ColumnLayout> labels);

/// Interns the relation `source` reads (a builder's view, or a relation of any layer) in `repository`: each row, then the
/// columns, then the relation.
template<typename V>
std::pair<ygg::FreeRelationView, bool> intern(ygg::FreeRelationRepository& repository, const V& source)
{
    auto relation = urd::data<ygg::Relation<ygg::Schema>>();
    auto schema = urd::data<ygg::Schema>();
    const auto types = source.columns() | std::views::transform(&ygg::ColumnLayout::type);
    schema.column_types.assign(types.begin(), types.end());
    relation.pool = repository.insert(schema).first.index();
    auto row = urd::data<ygg::Row<ygg::Schema>>();
    row.relation = relation.pool;
    for (const auto& held : source.rows())
        ygg::with_values(held,
                         [&](const auto& values)
                         {
                             row.values.assign(std::ranges::begin(values), std::ranges::end(values));
                             relation.rows.push_back(repository.insert(row).first.index());
                         });
    return intern_relation(repository, relation, source.columns());
}

std::pair<ygg::FreeRelationView, bool> intern(ygg::FreeRelationRepository& repository, const Relation& source);

/// `source` (of `repository`) under new columns: the same pool and rows.
ygg::FreeRelationView rename(ygg::FreeRelationRepository& repository, ygg::FreeRelationView source, std::span<const ygg::ColumnLayout> labels);

template<typename V>
Relation projected(const V& input, std::span<const urd::index<ygg::Column>> labels)
{
    const auto plan = kr::relational::make_projection_plan(input.columns(), labels);
    Relation out(plan.output_columns);
    kr::relational::Workspace workspace;
    kr::relational::project(input, plan, out, workspace);
    return out;
}

template<typename V>
Relation projected(const V& input, std::initializer_list<urd::index<ygg::Column>> labels)
{ return projected(input, std::span<const urd::index<ygg::Column>>(labels)); }

template<typename L, typename R>
Relation joined(const L& left_operand, const R& right_operand)
{
    const auto plan = kr::relational::make_join_plan(left_operand.columns(), right_operand.columns());
    Relation out(plan.output_columns);
    kr::relational::Workspace workspace;
    kr::relational::join(left_operand, right_operand, plan, out, workspace);
    return out;
}

template<typename L, typename R>
Relation unioned(const L& left_operand, const R& right_operand)
{
    const auto plan = kr::relational::make_set_plan(left_operand.columns(), right_operand.columns());
    Relation out(plan.output_columns);
    kr::relational::union_(left_operand, right_operand, plan, out);
    return out;
}

template<typename L, typename R>
Relation subtracted(const L& left_operand, const R& right_operand)
{
    const auto plan = kr::relational::make_set_plan(left_operand.columns(), right_operand.columns());
    Relation out(plan.output_columns);
    kr::relational::difference(left_operand, right_operand, plan, out);
    return out;
}

template<typename S, typename E, typename T>
Relation distances(const S& sources, const E& edges, const T& targets, const urd::data<kr::relational::DistancePlan>& plan)
{
    Relation out(plan.output_columns);
    kr::relational::DistanceWorkspace workspace(plan);
    kr::relational::distance(sources, edges, targets, plan, out, workspace);
    return out;
}
}  // namespace runir::tests::ops

/// Shared by the min-distance tests: relations borrowed as views, rows decoded to uint_t values, reference distances.
namespace runir::tests::distances
{
urd::Store<urd::sequence<ygg::FreeRelationBuilderView>> borrow_all(const urd::Store<urd::sequence<Relation>>& relations);

urd::Store<urd::sequence<ygg::uint_t>> decode(std::span<const ygg::Value> row);

/// A row's values, as it is held (a row view, or a builder's row child resolved), decoded.
template<typename R>
    requires(!std::convertible_to<const R&, std::span<const ygg::Value>>)
urd::Store<urd::sequence<ygg::uint_t>> decode(const R& row)
{
    const auto values = values_of(row);
    return decode(std::span<const ygg::Value>(values));
}

/// Half the distance to the targets in a supergraph of every state: consistent in all of them.
struct HalfDistance
{
    urd::Store<urd::map<urd::Store<urd::sequence<ygg::uint_t>>, ygg::uint_t>> distances;
    std::span<const ygg::ColumnLayout> columns;

    [[nodiscard]] ygg::uint_t estimate(std::span<const ygg::Value> vertex) const
    {
        const auto found = distances.find(decode(vertex));
        return found == distances.end() ? std::numeric_limits<ygg::uint_t>::max() : found->second / 2;
    }
};

/// Backward breadth-first distances to the targets over materialized edges.
urd::Store<urd::map<urd::Store<urd::sequence<ygg::uint_t>>, ygg::uint_t>>
distances_to(ygg::FreeRelationBuilderView edges, ygg::FreeRelationBuilderView targets, size_t k);
}  // namespace runir::tests::distances

#endif
