// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_OPTIMIZATION_TRANSLATION_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_OPTIMIZATION_TRANSLATION_HPP_

#include "runir/kr/relational/expression/syntax/query_construction.hpp"
#include "runir/kr/relational/expression/syntax/query_view.hpp"
#include "runir/kr/relational/expression/syntax/repository.hpp"

#include <runir/kr/relational/syntax/query.hpp>
#include <span>
#include <urd/repr/maps/unordered_flat_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::relational::expression::detail
{

/// Copies a query into a plan-layer query repository (runir::kr::relational::Repository); its leaves (atomic
/// queries, inputs, static subqueries are not leaves) become input slots, each distinct leaf one slot.
class QueryTranslator
{
    using YggQuery = runir::kr::relational::QueryView<>;
    using Label = urd::index<ygg::Column>;

public:
    QueryTranslator() = default;
    QueryTranslator(const QueryTranslator&) = delete;
    QueryTranslator& operator=(const QueryTranslator&) = delete;
    QueryTranslator(QueryTranslator&&) = delete;  // Translated views borrow the owned repository.
    QueryTranslator& operator=(QueryTranslator&&) = delete;
    ~QueryTranslator() = default;

    YggQuery translate(QueryView<> query);

    /// The projection of a translated query onto labels, so the optimizer can push a parent's projection down.
    YggQuery project(YggQuery query, std::span<const Label> labels);

    /// The leaf of each input slot, by slot.
    [[nodiscard]] const urd::Store<urd::sequence<QueryView<>>>& leaves() const noexcept { return m_leaves; }

private:
    template<typename Tag>
    YggQuery insert(urd::builder<runir::kr::relational::Query<Tag>, runir::kr::relational::Repository>& built)
    { return runir::kr::relational::insert_query(m_repository, m_builder, built); }

    template<typename Tag>
    YggQuery binary(YggQuery lhs, YggQuery rhs)
    {
        auto out = runir::kr::relational::checkout<runir::kr::relational::Query<Tag>>(m_builder);
        out->left_operand = lhs;
        out->right_operand = rhs;
        return insert(*out);
    }

    template<typename Tag>
    YggQuery unary(YggQuery arg, std::span<const Label> labels)
    {
        auto out = runir::kr::relational::checkout<runir::kr::relational::Query<Tag>>(m_builder);
        out->operand = arg;
        out->labels.assign(labels.begin(), labels.end());
        return insert(*out);
    }

    template<typename Tag>
    YggQuery translate_concrete(QueryView<> query, QueryView<Tag> concrete);

    runir::kr::relational::Repository m_repository;
    runir::kr::relational::Builder m_builder;
    urd::Store<urd::map<QueryView<>, YggQuery>> m_translated;
    urd::Store<urd::sequence<QueryView<>>> m_leaves;
};

}  // namespace runir::kr::relational::expression::detail

#endif
