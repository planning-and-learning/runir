// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/dl/syntax/query_construction.hpp"

#include "runir/kr/dl/syntax/construction_metadata.hpp"
#include "runir/kr/dl/syntax/repository.hpp"

#include <cstddef>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::dl::detail
{

void require_generic_join_order(std::string_view name,
                                const urd::Store<urd::sequence<urd::index<QueryColumn>>, urd::flat>& order,
                                const urd::Store<urd::sequence<urd::index<QueryColumn>>>& input_columns,
                                const ConstructorRepository& repository)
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

const urd::Store<urd::sequence<urd::index<QueryColumn>>, urd::flat>& get_query_columns(urd::index<Query<>> index, const ConstructorRepository& repository)
{
    return std::visit([&](auto concrete) -> const urd::Store<urd::sequence<urd::index<QueryColumn>>, urd::flat>& { return repository[concrete]->columns; },
                      repository[index]->variant);
}

void prepare(urd::data<Query<>>& data, const ConstructorRepository& repository)
{
    data.is_static = std::visit([&](auto index) { return infer_is_static(repository.view(index)); }, data.variant);
}

void prepare(urd::data<Numerical<SemanticFamily, DistanceTag>>& data, const ConstructorRepository& repository)
{
    const auto columns = [&](const auto& argument)
    {
        return std::visit(
            [&]<typename T>(urd::index<T> index) -> urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat>
            {
                if constexpr (std::same_as<T, Query<>>)
                {
                    const auto schema = schema_of(repository.view(index));
                    auto result = urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat>();
                    result.assign(schema.begin(), schema.end());
                    return result;
                }
                else
                    return lifted_columns(std::same_as<T, Constructor<ConceptTag>> ? 1 : 2);
            },
            argument);
    };
    const auto sources = columns(data.sources);
    const auto edges = columns(data.edges);
    const auto targets = columns(data.targets);
    data.plan = runir::kr::relational::make_distance_plan({ sources.data(), sources.size() },
                                                        { edges.data(), edges.size() },
                                                        { targets.data(), targets.size() },
                                                        distance_column);
}

void prepare(urd::data<DatalogProgram>& data, const ConstructorRepository& repository)
{
    const auto& datalog = repository.get_program_repository();
    auto arities = urd::Store<urd::sequence<std::optional<size_t>>>(data.inputs.size());
    const auto read = [&](runir::kr::datalog::RelationView relation)
    {
        if (!relation.input())
            return;
        const auto slot = relation.input_slot();
        if (slot >= data.inputs.size())
            throw std::invalid_argument("Datalog program: an input relation has no input query.");
        arities[slot] = relation.arity();
    };
    const auto atoms = [&](auto range)
    {
        for (const auto atom : range)
            read(atom.relation());
    };
    for (const auto rule : datalog.view(urd::index<runir::kr::datalog::Program>(data.program)).rules())
    {
        atoms(rule.atoms());
        atoms(rule.negated());
        for (const auto aggregate : rule.aggregates())
        {
            atoms(aggregate.atoms());
            atoms(aggregate.negated());
        }
    }
    data.is_static = true;
    for (size_t slot = 0; slot < data.inputs.size(); ++slot)
    {
        const auto input = repository.view(data.inputs[slot]);
        if (const auto& arity = arities[slot]; arity && *arity != schema_of(input).size())
            throw std::invalid_argument("Datalog program: an input query does not have its relation's arity.");
        data.is_static = data.is_static && input.is_static();
    }
}

}  // namespace runir::kr::dl::detail
