// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "query_helpers.hpp"

namespace runir::tests
{
ygg::FreeScratchRelations& scratch()
{
    static ygg::FreeScratchRelations relations;
    return relations;
}

ygg::FreeRelationBuilderView borrow(const Relation& relation)
{ return relation.view(); }
}  // namespace runir::tests

namespace runir::tests::qb
{
kr::database::QueryRepository repository()
{ return kr::database::QueryRepository(); }

kr::database::QueryBuilder& builder()
{
    static kr::database::QueryBuilder storage;
    return storage;
}

kr::database::QueryView<> require(const kr::database::QueryRepository& repository, kr::database::QueryView<> query)
{
    if (&query.context() != &repository)
        throw std::invalid_argument("Query: operand belongs to another repository.");
    return query;
}

kr::database::QueryView<> input(kr::database::QueryRepository& repository, size_t slot, std::span<const ygg::ColumnLayout> columns)
{
    auto data = kr::database::checkout<kr::database::Query<kr::database::QueryInputTag>>(builder());
    data->input_slot = slot;
    data->columns.assign(columns.begin(), columns.end());
    return kr::database::insert_query(repository, builder(), *data);
}

kr::database::QueryView<> input(kr::database::QueryRepository& repository, size_t slot, std::span<const urd::index<ygg::Column>> columns)
{ return input(repository, slot, columns_of(columns)); }

kr::database::QueryView<> input(kr::database::QueryRepository& repository, size_t slot, std::initializer_list<urd::index<ygg::Column>> columns)
{ return input(repository, slot, std::span<const urd::index<ygg::Column>>(columns)); }

kr::database::QueryView<> empty(kr::database::QueryRepository& repository, std::span<const ygg::ColumnLayout> columns)
{
    auto data = kr::database::checkout<kr::database::Query<kr::database::QueryEmptyTag>>(builder());
    data->columns.assign(columns.begin(), columns.end());
    return kr::database::insert_query(repository, builder(), *data);
}

kr::database::QueryView<> empty(kr::database::QueryRepository& repository, std::span<const urd::index<ygg::Column>> columns)
{ return empty(repository, columns_of(columns)); }

kr::database::QueryView<> empty(kr::database::QueryRepository& repository, std::initializer_list<urd::index<ygg::Column>> columns)
{ return empty(repository, std::span<const urd::index<ygg::Column>>(columns)); }

kr::database::QueryView<>
join(kr::database::QueryRepository& repository, kr::database::QueryView<> left_operand, kr::database::QueryView<> right_operand)
{ return binary<kr::database::QueryJoinTag>(repository, left_operand, right_operand); }

kr::database::QueryView<>
union_(kr::database::QueryRepository& repository, kr::database::QueryView<> left_operand, kr::database::QueryView<> right_operand)
{ return binary<kr::database::QueryUnionTag>(repository, left_operand, right_operand); }

kr::database::QueryView<>
difference(kr::database::QueryRepository& repository, kr::database::QueryView<> left_operand, kr::database::QueryView<> right_operand)
{ return binary<kr::database::QueryDifferenceTag>(repository, left_operand, right_operand); }

kr::database::QueryView<>
semijoin(kr::database::QueryRepository& repository, kr::database::QueryView<> left_operand, kr::database::QueryView<> right_operand)
{ return binary<kr::database::QuerySemijoinTag>(repository, left_operand, right_operand); }

kr::database::QueryView<>
antijoin(kr::database::QueryRepository& repository, kr::database::QueryView<> left_operand, kr::database::QueryView<> right_operand)
{ return binary<kr::database::QueryAntijoinTag>(repository, left_operand, right_operand); }

kr::database::QueryView<>
project(kr::database::QueryRepository& repository, kr::database::QueryView<> arg, std::span<const urd::index<ygg::Column>> labels)
{ return relabel<kr::database::QueryProjectTag>(repository, arg, labels); }

kr::database::QueryView<>
project(kr::database::QueryRepository& repository, kr::database::QueryView<> arg, std::initializer_list<urd::index<ygg::Column>> labels)
{ return project(repository, arg, std::span<const urd::index<ygg::Column>>(labels)); }

kr::database::QueryView<>
rename(kr::database::QueryRepository& repository, kr::database::QueryView<> arg, std::span<const urd::index<ygg::Column>> labels)
{ return relabel<kr::database::QueryRenameTag>(repository, arg, labels); }

kr::database::QueryView<>
rename(kr::database::QueryRepository& repository, kr::database::QueryView<> arg, std::initializer_list<urd::index<ygg::Column>> labels)
{ return rename(repository, arg, std::span<const urd::index<ygg::Column>>(labels)); }

kr::database::QueryView<>
select_equal(kr::database::QueryRepository& repository, kr::database::QueryView<> arg, urd::index<ygg::Column> left, urd::index<ygg::Column> right)
{
    auto data = kr::database::checkout<kr::database::Query<kr::database::QuerySelectEqualTag>>(builder());
    data->operand = require(repository, arg);
    data->left_column = left;
    data->right_column = right;
    return kr::database::insert_query(repository, builder(), *data);
}

kr::database::QueryView<>
select_encoded(kr::database::QueryRepository& repository, kr::database::QueryView<> arg, urd::index<ygg::Column> column, ygg::Value value, ygg::TypeId type)
{
    auto data = kr::database::checkout<kr::database::Query<kr::database::QuerySelectValueTag>>(builder());
    data->operand = require(repository, arg);
    data->column = column;
    data->constant = value;
    data->constant_type = type;
    return kr::database::insert_query(repository, builder(), *data);
}

kr::database::QueryView<> generic_join(kr::database::QueryRepository& repository,
                                              std::span<const kr::database::QueryView<>> inputs,
                                              std::span<const urd::index<ygg::Column>> variable_order,
                                              std::span<const urd::index<ygg::Column>> output_order)
{
    auto data = kr::database::checkout<kr::database::Query<kr::database::QueryGenericJoinTag>>(builder());
    for (const auto input : inputs)
        urd::append(data->inputs, require(repository, input));
    data->variable_order.assign(variable_order.begin(), variable_order.end());
    data->output_order.assign(output_order.begin(), output_order.end());
    return kr::database::insert_query(repository, builder(), *data);
}

kr::database::QueryView<> generic_join(kr::database::QueryRepository& repository,
                                              std::initializer_list<kr::database::QueryView<>> inputs,
                                              std::initializer_list<urd::index<ygg::Column>> variable_order,
                                              std::initializer_list<urd::index<ygg::Column>> output_order)
{
    return generic_join(repository,
                        std::span<const kr::database::QueryView<>>(inputs),
                        std::span<const urd::index<ygg::Column>>(variable_order),
                        std::span<const urd::index<ygg::Column>>(output_order));
}
}  // namespace runir::tests::qb

namespace runir::tests::ops
{
urd::Store<urd::sequence<ygg::ColumnLayout>> cols(std::initializer_list<urd::index<ygg::Column>> labels)
{ return qb::columns_of(labels); }

std::pair<ygg::FreeRelationView, bool>
intern_relation(ygg::FreeRelationRepository& repository, urd::data<ygg::Relation<ygg::Schema>>& relation, std::span<const ygg::ColumnLayout> labels)
{
    auto columns = urd::data<ygg::Columns>();
    columns.values.assign(labels.begin(), labels.end());
    relation.layout = repository.insert(columns).first.index();
    return repository.insert(relation);
}

std::pair<ygg::FreeRelationView, bool> intern(ygg::FreeRelationRepository& repository, const Relation& source)
{ return intern(repository, source.view()); }

ygg::FreeRelationView rename(ygg::FreeRelationRepository& repository, ygg::FreeRelationView source, std::span<const ygg::ColumnLayout> labels)
{
    auto relation = urd::data<ygg::Relation<ygg::Schema>>();
    relation.pool = repository.at(source.index())->pool;  // std::out_of_range where the repository holds no such relation
    for (const auto row : source.rows())
        relation.rows.push_back(row.index());
    return intern_relation(repository, relation, labels).first;
}
}  // namespace runir::tests::ops

namespace runir::tests::distances
{
urd::Store<urd::sequence<ygg::FreeRelationBuilderView>> borrow_all(const urd::Store<urd::sequence<Relation>>& relations)
{
    urd::Store<urd::sequence<ygg::FreeRelationBuilderView>> views;
    views.reserve(relations.size());
    for (const auto& relation : relations)
        views.push_back(relation.view());
    return views;
}

urd::Store<urd::sequence<ygg::uint_t>> decode(std::span<const ygg::Value> row)
{
    urd::Store<urd::sequence<ygg::uint_t>> values;
    values.reserve(row.size());
    for (const auto value : row)
        values.push_back(ygg::decode_value<ygg::uint_t>(value));
    return values;
}

urd::Store<urd::map<urd::Store<urd::sequence<ygg::uint_t>>, ygg::uint_t>>
distances_to(ygg::FreeRelationBuilderView edges, ygg::FreeRelationBuilderView targets, size_t k)
{
    urd::Store<urd::map<urd::Store<urd::sequence<ygg::uint_t>>, ygg::uint_t>> result;
    urd::Store<urd::sequence<urd::Store<urd::sequence<ygg::uint_t>>>> frontier;
    for (size_t i = 0; i < targets.rows().size(); ++i)
    {
        const auto vertex = decode(targets.row(i));
        if (result.emplace(vertex, 0).second)
            frontier.push_back(vertex);
    }
    for (ygg::uint_t level = 1; !frontier.empty(); ++level)
    {
        urd::Store<urd::sequence<urd::Store<urd::sequence<ygg::uint_t>>>> next;
        for (size_t i = 0; i < edges.rows().size(); ++i)
        {
            const auto edge = decode(edges.row(i));
            const auto from = urd::Store<urd::sequence<ygg::uint_t>>(edge.begin(), edge.begin() + static_cast<std::ptrdiff_t>(k));
            const auto to = urd::Store<urd::sequence<ygg::uint_t>>(edge.begin() + static_cast<std::ptrdiff_t>(k), edge.end());
            if (std::ranges::find(frontier, to) != frontier.end() && result.emplace(from, level).second)
                next.push_back(from);
        }
        frontier = std::move(next);
    }
    return result;
}
}  // namespace runir::tests::distances
