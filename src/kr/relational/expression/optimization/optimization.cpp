// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/expression/optimization/optimization.hpp"

#include "runir/kr/relational/expression/optimization/translation.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <variant>

namespace runir::kr::relational::expression
{

namespace
{

urd::Store<urd::sequence<urd::index<QueryColumn>>, urd::flat> query_columns_from_labels(std::span<const urd::index<ygg::Column>> labels)
{
    urd::Store<urd::sequence<urd::index<QueryColumn>>, urd::flat> columns;
    for (const auto label : labels)
        columns.push_back(urd::index<QueryColumn>(label.value));
    return columns;
}

template<typename Tag>
QueryView<> insert_query(Repository& repository, urd::data<Query<Tag>>& data)
{
    const auto concrete = repository.insert(data).first;
    auto wrapper = urd::data<Query<>>();
    wrapper.variant = concrete.index();
    return repository.insert(wrapper).first;
}

/// Inserts the runir counterparts of a plan's nodes; input slots map back to leaves. Returns the roots in plan order.
urd::Store<urd::sequence<QueryView<>>> lower(const runir::kr::relational::QueryPlan& plan, std::span<const QueryView<>> leaves, Repository& repository)
{
    using YggIndex = urd::index<runir::kr::relational::Query<>>;
    urd::Store<urd::map<YggIndex, QueryView<>>, urd::dense> lowered;
    lowered.reserve(plan.node_count());
    const auto lowered_at = [&](YggIndex index) { return lowered.at(index); };
    const auto child = [&](runir::kr::relational::QueryView<> node) { return lowered_at(node.index()); };
    for (size_t i = 0; i < plan.node_count(); ++i)
    {
        const auto index = YggIndex(static_cast<ygg::uint_t>(i));
        const auto query = std::visit(
            [&]<typename Tag>(runir::kr::relational::QueryView<Tag> node) -> QueryView<>
            {
                if constexpr (std::same_as<Tag, runir::kr::relational::QueryInputTag>)
                    return leaves[node.input_slot()];
                else if constexpr (std::same_as<Tag, runir::kr::relational::QueryJoinTag>)
                {
                    auto data = urd::data<Query<QueryJoinTag>>(child(node.left_operand()).index(), child(node.right_operand()).index(), {}, {});
                    return insert_query(repository, data);
                }
                else if constexpr (std::same_as<Tag, runir::kr::relational::QueryUnionTag>)
                {
                    auto data = urd::data<Query<QueryUnionTag>>(child(node.left_operand()).index(), child(node.right_operand()).index(), {}, {});
                    return insert_query(repository, data);
                }
                else if constexpr (std::same_as<Tag, runir::kr::relational::QueryDifferenceTag>)
                {
                    auto data = urd::data<Query<QueryDifferenceTag>>(child(node.left_operand()).index(), child(node.right_operand()).index(), {}, {});
                    return insert_query(repository, data);
                }
                else if constexpr (std::same_as<Tag, runir::kr::relational::QueryProjectTag>)
                {
                    auto data = urd::data<Query<QueryProjectTag>>(child(node.operand()).index(), query_columns_from_labels(node.labels()), {});
                    return insert_query(repository, data);
                }
                else if constexpr (std::same_as<Tag, runir::kr::relational::QueryRenameTag>)
                {
                    auto data = urd::data<Query<QueryRenameTag>>(child(node.operand()).index(), query_columns_from_labels(node.labels()), {});
                    return insert_query(repository, data);
                }
                else if constexpr (std::same_as<Tag, runir::kr::relational::QuerySelectEqualTag>)
                {
                    auto data = urd::data<Query<QuerySelectEqualTag>>(child(node.operand()).index(),
                                                                      urd::index<QueryColumn>(node.left_column().value),
                                                                      urd::index<QueryColumn>(node.right_column().value),
                                                                      {},
                                                                      {});
                    return insert_query(repository, data);
                }
                else if constexpr (std::same_as<Tag, runir::kr::relational::QuerySelectValueTag>)
                {
                    auto data = urd::data<Query<QuerySelectValueTag>>(child(node.operand()).index(),
                                                                      urd::index<QueryColumn>(node.column().value),
                                                                      urd::index<tyr::formalism::Object>(ygg::decode_value<ygg::uint_t>(node.constant())),
                                                                      {},
                                                                      {});
                    return insert_query(repository, data);
                }
                else if constexpr (std::same_as<Tag, runir::kr::relational::QueryGenericJoinTag>)
                {
                    const auto inputs = node.inputs();
                    if (inputs.empty())
                        throw std::logic_error("Query optimization: a generic join without inputs has no runir counterpart.");
                    const auto output_order = query_columns_from_labels(node.output_order());
                    if (inputs.size() == 1)
                    {
                        // A single input only reorders its columns.
                        const auto input = child(inputs.front());
                        if (std::ranges::equal(columns_of(input), output_order, {}, [](auto column) { return column.index(); }))
                            return input;
                        auto data = urd::data<Query<QueryProjectTag>>(input.index(), output_order, {});
                        return insert_query(repository, data);
                    }
                    urd::Store<urd::sequence<urd::index<Query<>>>, urd::flat> args;
                    for (const auto input : inputs)
                        args.push_back(child(input).index());
                    auto data = urd::data<Query<QueryGenericJoinTag>>(std::move(args), query_columns_from_labels(node.variable_order()), output_order, {}, {});
                    return insert_query(repository, data);
                }
                else if constexpr (std::same_as<Tag, runir::kr::relational::QueryEmptyTag>)
                {
                    urd::Store<urd::sequence<urd::index<QueryColumn>>, urd::flat> columns;
                    for (const auto column : node.columns())
                    {
                        if (column.type != ygg::type_id<urd::index<tyr::formalism::Object>>)
                            throw std::logic_error("Query optimization: an empty relation has a non-object column.");
                        columns.push_back(urd::index<QueryColumn>(column.label.value));
                    }
                    auto data = urd::data<Query<QueryEmptyTag>>(std::move(columns), {});
                    return insert_query(repository, data);
                }
                else
                    throw std::logic_error("Query optimization: runir queries have no distance relations.");
            },
            plan[index].variant());
        lowered.insert_or_assign(index, query);
    }
    urd::Store<urd::sequence<QueryView<>>> roots;
    for (const auto root : plan.roots())
        roots.push_back(lowered.at(root));
    return roots;
}

}  // namespace

urd::Store<urd::sequence<QueryView<>>> leaves_of(QueryView<> query)
{
    auto translator = detail::QueryTranslator();
    translator.translate(query);
    return translator.leaves();
}

QueryView<> QueryOptimizer::optimize(QueryView<> root, const std::optional<Labels>& required, runir::kr::relational::Evaluation evaluation)
{
    // Keyed as asked: no required labels (every column) and none required (no column) are different queries.
    const auto key = std::tuple { root, required, evaluation };
    if (const auto it = m_optimized.find(key); it != m_optimized.end())
        return it->second;
    auto translator = detail::QueryTranslator();
    auto translated = translator.translate(root);
    if (required)
        translated = translator.project(translated, *required);
    auto statistics = runir::kr::relational::Statistics();
    statistics.objects = m_statistics->objects;
    const auto& leaves = translator.leaves();
    for (size_t slot = 0; slot < leaves.size(); ++slot)
        if (const auto it = m_statistics->leaves.find(leaves[slot]); it != m_statistics->leaves.end())
            statistics.inputs.emplace(slot, it->second);
    const auto plan = runir::kr::relational::optimize(std::span<const runir::kr::relational::QueryView<>>(&translated, 1),
                                                      std::span<const runir::kr::relational::Evaluation>(&evaluation, 1),
                                                      statistics);
    const auto result = lower(plan, leaves, *m_repository).front();
    m_optimized.emplace(key, result);
    return result;
}

}  // namespace runir::kr::relational::expression
