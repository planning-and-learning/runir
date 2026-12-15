// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_SYNTAX_OPERATOR_BUILDER_HPP_
#define RUNIR_KR_RELATIONAL_SYNTAX_OPERATOR_BUILDER_HPP_

#include "runir/kr/relational/syntax/query.hpp"

#include <concepts>
#include <span>

namespace runir::kr::relational
{

/// Constructs queries in a repository: checkout, fill, insert_query.
class OperatorBuilder
{
    QueryRepository* m_repository;
    QueryBuilder* m_builder;

public:
    OperatorBuilder(QueryRepository& repository, QueryBuilder& builder) : m_repository(&repository), m_builder(&builder) {}

    QueryRepository& repository() noexcept { return *m_repository; }

    QueryBuilder& builder() noexcept { return *m_builder; }

    template<class Tag, std::invocable<urd::builder<Query<Tag>, QueryRepository>&> Fill>
    QueryView<> make(Fill fill)
    {
        auto data = checkout<Query<Tag>>(*m_builder);
        fill(*data);
        return insert_query(*m_repository, *m_builder, *data);
    }

    QueryView<> empty(std::span<const ygg::ColumnLayout> columns);

    template<class Tag>
    QueryView<> binary(QueryView<> left_operand, QueryView<> right_operand)
    {
        return make<Tag>(
            [&](auto& data)
            {
                data.left_operand = left_operand;
                data.right_operand = right_operand;
            });
    }

    template<class Tag>
    QueryView<> relabel(QueryView<> arg, std::span<const urd::index<ygg::Column>> labels)
    {
        return make<Tag>(
            [&](auto& data)
            {
                data.operand = arg;
                data.labels.assign(labels.begin(), labels.end());
            });
    }

    QueryView<> join(QueryView<> left_operand, QueryView<> right_operand);

    /// The source's operation over schema-identical children of this repository.
    QueryView<> clone(QueryView<> source, std::span<const QueryView<>> children) { return detail::clone_query(source, children, *m_repository, *m_builder); }

    /// Keeps the query's columns with the given labels, in that order.
    QueryView<> project(QueryView<> query, std::span<const urd::index<ygg::Column>> labels);

    /// Keeps the query's columns whose labels occur in the sorted set, in schema order.
    QueryView<> restrict(QueryView<> query, std::span<const urd::index<ygg::Column>> keep);

    /// Generic Join over the atoms; the variable order is also the output order.
    QueryView<> generic_join(std::span<const QueryView<>> atoms, std::span<const urd::index<ygg::Column>> order);
};

}  // namespace runir::kr::relational

#endif
