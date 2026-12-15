// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_DL_OPTIMIZATION_OPTIMIZATION_HPP_
#define RUNIR_KR_FEATURES_DL_OPTIMIZATION_OPTIMIZATION_HPP_

#include "runir/kr/dl/optimization/optimization.hpp"
#include "runir/kr/features/dl/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/policy/optimization/optimization.hpp"

#include <stdexcept>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>
#include <yggdrasil/formalism/interning.hpp>

namespace runir::kr::features::dl
{

/// Leaf policy for runir::kr::policy::RecordOptimizer: optimizes a concrete DL feature's expression and keeps its symbol. One DL optimizer
/// serves the whole record, so features share rewritten subexpressions.
class FeatureOptimizer
{
public:
    FeatureOptimizer(runir::kr::dl::ConstructorRepository& repository, const runir::kr::dl::QueryStatistics& statistics) : m_optimizer(repository, statistics)
    {
    }

    template<typename FeatureTag, runir::kr::policy::RecordRepository Repository>
    runir::kr::policy::RecordView<Repository, ConcreteFeature<FeatureTag>> rewrite(runir::kr::policy::RecordView<Repository, ConcreteFeature<FeatureTag>> view,
                                                                        Repository& repository)
    {
        const auto expression = view.feature();
        const auto optimized = m_optimizer.optimize(expression);
        if (optimized == expression)
            return view;
        auto data = urd::data<ConcreteFeature<FeatureTag>>(optimized.index(), view.symbol());
        return repository.insert(data).first;
    }

private:
    runir::kr::dl::QueryOptimizer m_optimizer;
};

/// Leaf policy for runir::kr::policy::RecordCollector: adds a concrete DL feature's expression to one DL statistics collector.
class FeatureStatisticsCollector
{
public:
    template<typename FeatureTag, runir::kr::policy::RecordRepository Repository>
    void add(runir::kr::policy::RecordView<Repository, ConcreteFeature<FeatureTag>> view)
    { m_collector.add(view.feature()); }

    [[nodiscard]] const runir::kr::dl::QueryStatisticsCollector& collector() const noexcept { return m_collector; }

private:
    runir::kr::dl::QueryStatisticsCollector m_collector;
};

/// Optimizes the queries of any policy record (a policy program, module or rule, a classifier, or a
/// single feature) and returns the rewritten record in the same repositories.
template<typename T>
runir::kr::policy::RecordView<runir::kr::policy::Repository, T> optimize(runir::kr::policy::RecordView<runir::kr::policy::Repository, T> object, runir::kr::policy::Repository& repository, const runir::kr::dl::QueryStatistics& statistics = {})
{
    if (&object.context() != &repository)
        throw std::invalid_argument("optimize: the object belongs to another repository.");
    auto optimizer = runir::kr::policy::RecordOptimizer<runir::kr::policy::Repository, FeatureOptimizer>(
        repository,
        FeatureOptimizer(repository.template get<runir::kr::dl::ConstructorRepository>(), statistics));
    return optimizer.template optimize<T>(object);
}

/// Leaf statistics of every query in a policy record; contexts holds one state evaluation context per sample state. Leaves
/// empty in every sample are reported in warnings.
template<tyr::TaskKind Kind, typename T, runir::kr::dl::semantics::StateEvaluationContextConcept<Kind> Context>
runir::kr::dl::QueryStatistics
collect_query_statistics(runir::kr::policy::RecordView<runir::kr::policy::Repository, T> object, const urd::Store<urd::sequence<Context*>>& contexts, ygg::diagnostics::Warnings& warnings)
{
    auto collector = runir::kr::policy::RecordCollector<runir::kr::policy::Repository, FeatureStatisticsCollector>();
    collector.template add<T>(object);
    return collector.leaves().collector().template measure<Kind>(contexts, warnings);
}

/// A sampler for the query leaves of a policy record, to measure sample states one at a time with bounded memory.
template<typename T>
runir::kr::dl::QueryStatisticsSampler query_statistics_sampler(runir::kr::policy::RecordView<runir::kr::policy::Repository, T> object)
{
    auto collector = runir::kr::policy::RecordCollector<runir::kr::policy::Repository, FeatureStatisticsCollector>();
    collector.template add<T>(object);
    return collector.leaves().collector().sampler();
}

}  // namespace runir::kr::features::dl

#endif
