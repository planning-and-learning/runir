// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/syntax/operator_builder.hpp"

#include <algorithm>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::relational
{
QueryView<> OperatorBuilder::empty(std::span<const ygg::ColumnLayout> columns)
{
    return make<QueryEmptyTag>([&](auto& data) { data.columns.assign(columns.begin(), columns.end()); });
}

QueryView<> OperatorBuilder::join(QueryView<> left_operand, QueryView<> right_operand) { return binary<QueryJoinTag>(left_operand, right_operand); }

QueryView<> OperatorBuilder::project(QueryView<> query, std::span<const urd::index<ygg::Column>> labels)
{
    if (std::ranges::equal(columns_of(query), labels, {}, &ygg::ColumnLayout::label))
        return query;
    return relabel<QueryProjectTag>(query, labels);
}

QueryView<> OperatorBuilder::restrict(QueryView<> query, std::span<const urd::index<ygg::Column>> keep)
{
    urd::Store<urd::sequence<urd::index<ygg::Column>>> labels;
    for (const auto& column : columns_of(query))
        if (std::ranges::binary_search(keep, column.label))
            labels.push_back(column.label);
    return project(query, labels);
}

QueryView<> OperatorBuilder::generic_join(std::span<const QueryView<>> atoms, std::span<const urd::index<ygg::Column>> order)
{
    return make<QueryGenericJoinTag>(
        [&](auto& data)
        {
            for (const auto atom : atoms)
                urd::append(data.inputs, atom);
            data.variable_order.assign(order.begin(), order.end());
            data.output_order.assign(order.begin(), order.end());
        });
}
}
