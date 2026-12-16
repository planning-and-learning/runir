// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/expression/optimization/translation.hpp"

#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <variant>

namespace runir::kr::relational::expression::detail
{

QueryTranslator::YggQuery QueryTranslator::translate(QueryView<> query)
{
    if (const auto it = m_translated.find(query); it != m_translated.end())
        return it->second;
    const auto result = std::visit([&]<typename Tag>(QueryView<Tag> concrete) { return translate_concrete(query, concrete); }, query.variant());
    m_translated.emplace(query, result);
    return result;
}

QueryTranslator::YggQuery QueryTranslator::project(YggQuery query, std::span<const Label> labels)
{ return unary<runir::kr::relational::QueryProjectTag>(query, labels); }

template<typename Tag>
QueryTranslator::YggQuery QueryTranslator::translate_concrete(QueryView<> query, QueryView<Tag> concrete)
{
    if constexpr (is_atomic_state_tag_v<Tag> || is_atomic_goal_tag_v<Tag> || QueryInputTag<Tag>)
    {
        auto out = runir::kr::relational::checkout<runir::kr::relational::Query<runir::kr::relational::QueryInputTag>>(m_builder);
        out->input_slot = m_leaves.size();
        const auto columns = concrete.schema();
        out->columns.assign(columns.begin(), columns.end());
        m_leaves.push_back(query);
        return insert(*out);
    }
    else if constexpr (std::same_as<Tag, QueryJoinTag>)
        return binary<runir::kr::relational::QueryJoinTag>(translate(concrete.left_operand()), translate(concrete.right_operand()));
    else if constexpr (std::same_as<Tag, QueryUnionTag>)
        return binary<runir::kr::relational::QueryUnionTag>(translate(concrete.left_operand()), translate(concrete.right_operand()));
    else if constexpr (std::same_as<Tag, QueryDifferenceTag>)
        return binary<runir::kr::relational::QueryDifferenceTag>(translate(concrete.left_operand()), translate(concrete.right_operand()));
    else if constexpr (std::same_as<Tag, QueryProjectTag>)
        return unary<runir::kr::relational::QueryProjectTag>(translate(concrete.operand()), query_labels(concrete.columns()));
    else if constexpr (std::same_as<Tag, QueryRenameTag>)
        return unary<runir::kr::relational::QueryRenameTag>(translate(concrete.operand()), query_labels(concrete.columns()));
    else if constexpr (std::same_as<Tag, QuerySelectEqualTag>)
    {
        auto out = runir::kr::relational::checkout<runir::kr::relational::Query<runir::kr::relational::QuerySelectEqualTag>>(m_builder);
        out->operand = translate(concrete.operand());
        out->left_column = Label(concrete.left_column().index().value);
        out->right_column = Label(concrete.right_column().index().value);
        return insert(*out);
    }
    else if constexpr (std::same_as<Tag, QuerySelectValueTag>)
    {
        using Object = urd::index<ygg::formalism::Object>;
        auto out = runir::kr::relational::checkout<runir::kr::relational::Query<runir::kr::relational::QuerySelectValueTag>>(m_builder);
        out->operand = translate(concrete.operand());
        out->column = Label(concrete.column().index().value);
        out->constant = ygg::encode_value(Object(concrete.object().index().value));
        out->constant_type = ygg::type_id<Object>;
        return insert(*out);
    }
    else if constexpr (std::same_as<Tag, QueryGenericJoinTag>)
    {
        auto out = runir::kr::relational::checkout<runir::kr::relational::Query<runir::kr::relational::QueryGenericJoinTag>>(m_builder);
        for (const auto arg : concrete.args())
            urd::append(out->inputs, translate(arg));
        const auto variable_order = query_labels(concrete.variable_order());
        const auto output_order = query_labels(concrete.output_order());
        out->variable_order.assign(variable_order.begin(), variable_order.end());
        out->output_order.assign(output_order.begin(), output_order.end());
        return insert(*out);
    }
    else if constexpr (std::same_as<Tag, QueryEmptyTag>)
    {
        auto out = runir::kr::relational::checkout<runir::kr::relational::Query<runir::kr::relational::QueryEmptyTag>>(m_builder);
        const auto columns = concrete.schema();
        out->columns.assign(columns.begin(), columns.end());
        return insert(*out);
    }
    else
        static_assert(false, "unhandled query constructor");
}

}  // namespace runir::kr::relational::expression::detail
