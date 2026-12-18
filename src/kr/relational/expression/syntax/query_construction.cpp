// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/expression/syntax/query_construction.hpp"

#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/repository.hpp"
#include "runir/kr/relational/expression/syntax/repository.hpp"

#include <cstddef>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::relational::expression::detail
{

void require_generic_join_order(std::string_view name,
                                const urd::Store<urd::sequence<urd::index<QueryColumn>>, urd::flat>& order,
                                const urd::Store<urd::sequence<urd::index<QueryColumn>>>& input_columns,
                                const Repository& repository)
{
    const auto column_name = [&](urd::index<QueryColumn> column) { return std::string(urd::resolve(column, repository).name()); };
    for (size_t i = 0; i < order.size(); ++i)
    {
        if (std::ranges::find(input_columns, order[i]) == input_columns.end())
            throw std::invalid_argument("q_generic_join: " + std::string(name) + " lists column `" + column_name(order[i]) + "`, which no input has.");
        const auto preceding = std::views::take(order, static_cast<std::ptrdiff_t>(i));
        if (std::ranges::find(preceding, order[i]) != preceding.end())
            throw std::invalid_argument("q_generic_join: " + std::string(name) + " lists column `" + column_name(order[i]) + "` twice.");
    }
    for (const auto column : input_columns)
        if (std::ranges::find(order, column) == order.end())
            throw std::invalid_argument("q_generic_join: " + std::string(name) + " is missing column `" + column_name(column) + "`.");
}

const urd::Store<urd::sequence<urd::index<QueryColumn>>, urd::flat>& get_query_columns(urd::index<Query<>> index, const Repository& repository)
{
    return std::visit([&](auto concrete) -> const urd::Store<urd::sequence<urd::index<QueryColumn>>, urd::flat>& { return repository[concrete]->columns; },
                      repository[index]->variant);
}

void prepare_for_insert(const Repository& repository, urd::data<Query<>>& data)
{
    data.is_static = std::visit([&](auto index) { return infer_is_static(repository.view(index)); }, data.variant);
}

}  // namespace runir::kr::relational::expression::detail
