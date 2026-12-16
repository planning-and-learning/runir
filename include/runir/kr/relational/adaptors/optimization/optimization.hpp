// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_ADAPTORS_OPTIMIZATION_OPTIMIZATION_HPP_
#define RUNIR_KR_RELATIONAL_ADAPTORS_OPTIMIZATION_OPTIMIZATION_HPP_

#include "runir/kr/features/semantics/evaluation.hpp"
#include "runir/kr/features/semantics/state_evaluation_context.hpp"
#include "runir/kr/policy/optimization/optimization.hpp"
#include "runir/kr/relational/adaptors/semantics/evaluation.hpp"
#include "runir/kr/relational/adaptors/syntax/feature_view.hpp"
#include "runir/kr/relational/expression/optimization/optimization.hpp"

#include <algorithm>
#include <stdexcept>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <variant>

namespace runir::kr::relational::adaptors
{

/// Leaf policy for runir::kr::policy::RecordOptimizer: optimizes a relational feature's query. One query optimizer
/// serves the whole record, so features share rewritten subqueries.
class FeatureOptimizer
{
public:
    FeatureOptimizer(runir::kr::relational::expression::Repository& repository, const runir::kr::relational::expression::QueryStatistics& statistics) :
        m_optimizer(repository, statistics)
    {
    }

    template<QueryCategory Category, runir::kr::policy::RecordRepository Repository>
    runir::kr::policy::RecordView<Repository, ConcreteFeature<Category>> rewrite(runir::kr::policy::RecordView<Repository, ConcreteFeature<Category>> view,
                                                                                 Repository& repository)
    {
        const auto query = view.query();
        const auto optimized = m_optimizer.optimize(query);
        // A query's tuples are read positionally: an optimized query replaces it only with the same columns in the same
        // order.
        if (optimized == query
            || !std::ranges::equal(runir::kr::relational::expression::schema_of(optimized), runir::kr::relational::expression::schema_of(query)))
            return view;
        auto data = urd::data<ConcreteFeature<Category>>(optimized.index());
        return repository.insert(data).first;
    }

private:
    runir::kr::relational::expression::QueryOptimizer m_optimizer;
};

/// Leaf policy for runir::kr::policy::RecordCollector: adds a relational feature's query to one statistics collector.
class FeatureStatisticsCollector
{
public:
    template<QueryCategory Category, runir::kr::policy::RecordRepository Repository>
    void add(runir::kr::policy::RecordView<Repository, ConcreteFeature<Category>> view)
    { m_collector.add(view.query()); }

    [[nodiscard]] const runir::kr::relational::expression::QueryStatisticsCollector& collector() const noexcept { return m_collector; }

private:
    runir::kr::relational::expression::QueryStatisticsCollector m_collector;
};

/// Measures the leaves of a policy record's queries one sample state at a time: a leaf is evaluated in a state's feature
/// context (features::StateContext), an atomic leaf from its state, an input from the feature bound to it.
class QueryStatisticsSampler
{
public:
    QueryStatisticsSampler(runir::kr::relational::expression::QueryStatisticsSampler sampler, const runir::kr::features::Repository& repository) :
        m_sampler(std::move(sampler)),
        m_repository(&repository)
    {
    }

    /// Evaluates every leaf in the state of `context` and adds the sample.
    template<tyr::TaskKind Kind, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
    void add(Context& context)
    {
        auto& language_context = context.template language_context<runir::kr::features::language_position<ConcreteFeature<runir::kr::features::RelationTag>>>();
        m_sampler.add(language_context.objects(),
                      [&](runir::kr::relational::expression::QueryView<> leaf, const auto& add)
                      {
                          auto values = runir::kr::features::BoundValues {};
                          std::visit(
                              [&]<typename Tag>(runir::kr::relational::expression::QueryView<Tag> query)
                              {
                                  if constexpr (runir::kr::relational::expression::QueryInputTag<Tag>)
                                  {
                                      const auto bound = query.feature();
                                      values.assign(bound, runir::kr::features::evaluate<Kind>(bound, context), runir::kr::features::change<Kind>(bound, context));
                                  }
                              },
                              leaf.variant());
                          add(language_context.leaf(leaf, values, *m_repository));
                      });
    }

    /// The statistics of the added samples; leaves empty in every sample are reported in warnings.
    [[nodiscard]] runir::kr::relational::expression::QueryStatistics finish(ygg::diagnostics::Warnings& warnings) const { return m_sampler.finish(warnings); }

private:
    runir::kr::relational::expression::QueryStatisticsSampler m_sampler;
    const runir::kr::features::Repository* m_repository;
};

/// Optimizes the queries of any policy record (a policy program, module or rule, a classifier, or a single feature) and
/// returns the rewritten record in the same repositories.
template<typename T>
runir::kr::policy::RecordView<runir::kr::features::Repository, T> optimize(runir::kr::policy::RecordView<runir::kr::features::Repository, T> object,
                                                                         runir::kr::features::Repository& repository,
                                                                         const runir::kr::relational::expression::QueryStatistics& statistics = {})
{
    if (&object.context() != &repository)
        throw std::invalid_argument("optimize: the object belongs to another repository.");
    auto optimizer = runir::kr::policy::RecordOptimizer<runir::kr::features::Repository, FeatureOptimizer>(
        repository,
        FeatureOptimizer(repository.template get<runir::kr::relational::expression::Repository>(), statistics));
    return optimizer.template optimize<T>(object);
}

/// A sampler for the query leaves of a policy record, to measure sample states one at a time with bounded memory.
template<typename T>
QueryStatisticsSampler query_statistics_sampler(runir::kr::policy::RecordView<runir::kr::features::Repository, T> object)
{
    auto collector = runir::kr::policy::RecordCollector<runir::kr::features::Repository, FeatureStatisticsCollector>();
    collector.template add<T>(object);
    return QueryStatisticsSampler(collector.leaves().collector().sampler(), object.context());
}

/// Leaf statistics of every query in a policy record; contexts holds one state's feature context per sample state.
/// Leaves empty in every sample are reported in warnings.
template<tyr::TaskKind Kind, typename T, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
runir::kr::relational::expression::QueryStatistics collect_query_statistics(runir::kr::policy::RecordView<runir::kr::features::Repository, T> object,
                                                                            const urd::Store<urd::sequence<Context*>>& contexts,
                                                                            ygg::diagnostics::Warnings& warnings)
{
    auto sampler = query_statistics_sampler(object);
    for (auto* context : contexts)
        sampler.template add<Kind>(*context);
    return sampler.finish(warnings);
}

}  // namespace runir::kr::relational::adaptors

#endif
