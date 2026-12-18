// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_OUTPUTS_OPTIMIZATION_OPTIMIZATION_HPP_
#define RUNIR_KR_RELATIONAL_OUTPUTS_OPTIMIZATION_OPTIMIZATION_HPP_

#include "runir/kr/features/semantics/evaluation.hpp"
#include "runir/kr/features/semantics/context.hpp"
#include "runir/kr/policy/optimization/optimization.hpp"
#include "runir/kr/relational/outputs/semantics/evaluation.hpp"
#include "runir/kr/relational/outputs/syntax/feature_view.hpp"
#include "runir/kr/relational/expression/optimization/optimization.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <string_view>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <variant>

namespace runir::kr::relational::outputs
{

/// Leaf policy for runir::kr::policy::RecordOptimizer: optimizes the query of a relation feature that is relational (its
/// concrete feature, of the expression repository, rewritten there). One query optimizer serves the whole record, so
/// features share rewritten subqueries.
class FeatureOptimizer
{
public:
    FeatureOptimizer(runir::kr::relational::expression::Repository& repository, const runir::kr::relational::expression::QueryStatistics& statistics) :
        m_optimizer(repository, statistics)
    {
    }

    runir::kr::features::FeatureView<runir::kr::features::RelationTag> rewrite(runir::kr::features::FeatureView<runir::kr::features::RelationTag> feature,
                                                                            runir::kr::features::Repository& repository)
    {
        return std::visit(
            [&]<typename Concrete>(Concrete concrete) -> runir::kr::features::FeatureView<runir::kr::features::RelationTag>
            {
                if constexpr (std::same_as<Concrete, ConcreteFeatureView<runir::kr::features::RelationTag>>)
                {
                    const auto query = concrete.query();
                    const auto optimized = m_optimizer.optimize(query);
                    // A query's tuples are read positionally: an optimized query replaces it only with the same columns
                    // in the same order.
                    if (optimized == query
                        || !std::ranges::equal(runir::kr::relational::expression::schema_of(optimized),
                                               runir::kr::relational::expression::schema_of(query)))
                        return feature;
                    auto concrete_data = urd::data<ConcreteFeature<runir::kr::features::RelationTag>>(optimized.index());
                    const auto rewritten = repository.template get<runir::kr::relational::expression::Repository>().insert(concrete_data).first;
                    auto data = urd::data<runir::kr::features::Feature<runir::kr::features::RelationTag>>(rewritten.index(),
                                                                                                      std::string(std::string_view(feature.symbol())),
                                                                                                      false);  // is_static derived on insert
                    return repository.insert(data).first;
                }
                else
                    return feature;
            },
            feature.variant());
    }

private:
    runir::kr::relational::expression::QueryOptimizer m_optimizer;
};

/// Leaf policy for runir::kr::policy::RecordCollector: adds the query of a relation feature that is relational to one
/// statistics collector.
class FeatureStatisticsCollector
{
public:
    void add(runir::kr::features::FeatureView<runir::kr::features::RelationTag> feature)
    {
        std::visit(
            [&]<typename Concrete>(Concrete concrete)
            {
                if constexpr (std::same_as<Concrete, ConcreteFeatureView<runir::kr::features::RelationTag>>)
                    m_collector.add(concrete.query());
            },
            feature.variant());
    }

    [[nodiscard]] const runir::kr::relational::expression::QueryStatisticsCollector& collector() const noexcept { return m_collector; }

private:
    runir::kr::relational::expression::QueryStatisticsCollector m_collector;
};

/// Measures the leaves of a policy record's queries one sample state at a time: a leaf is evaluated in a state's feature
/// context (features::Context), an atomic leaf from its state, an input from the feature bound to it.
class QueryStatisticsSampler
{
public:
    QueryStatisticsSampler(runir::kr::relational::expression::QueryStatisticsSampler sampler, const runir::kr::features::Repository& repository) :
        m_sampler(std::move(sampler)),
        m_repository(&repository)
    {
    }

    /// Evaluates every leaf in the state of `context` (in its evaluator's relational units) and adds the sample.
    template<tyr::TaskKind Kind>
    void add(const runir::kr::features::Context<Kind>& context)
    {
        constexpr auto position = runir::kr::features::language_position<ConcreteFeature<runir::kr::features::RelationTag>>;
        context.enter();
        auto language_context = std::visit([&](auto* evaluator) { return runir::kr::features::UnitContext<Units, Kind> { evaluator->template units<position>(), context }; },
                                           context.evaluator());
        m_sampler.add(static_cast<std::size_t>(context.state().context().task()->task().num_objects()),
                      [&](runir::kr::relational::expression::QueryView<> leaf, const auto& add)
                      {
                          std::visit(
                              [&]<typename Tag>(runir::kr::relational::expression::QueryView<Tag> query)
                              {
                                  if constexpr (runir::kr::relational::expression::QueryInputTag<Tag>)
                                  {
                                      const auto input = query.input();
                                      if (!bound(input, context))
                                      {
                                          auto bound_read = runir::kr::features::read<Kind>(input.feature(), context);
                                          bind_input(input, std::move(bound_read.value), std::move(bound_read.change), context);
                                      }
                                  }
                              },
                              leaf.variant());
                          add(runir::kr::features::read<runir::kr::features::RelationTag>(language_context, leaf).unit.result());
                      });
    }

    /// The statistics of the added samples; leaves empty in every sample are reported in warnings.
    [[nodiscard]] runir::kr::relational::expression::QueryStatistics finish(ygg::diagnostics::Warnings& warnings) const { return m_sampler.finish(warnings); }

private:
    runir::kr::relational::expression::QueryStatisticsSampler m_sampler;
    const runir::kr::features::Repository* m_repository;
};

/// Optimizes the queries of a record of the features repository (a feature) and returns the rewritten record.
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

/// A sampler for the query leaves of a record of the features repository, to measure sample states one at a time with bounded memory.
template<typename T>
QueryStatisticsSampler query_statistics_sampler(runir::kr::policy::RecordView<runir::kr::features::Repository, T> object)
{
    auto collector = runir::kr::policy::RecordCollector<runir::kr::features::Repository, FeatureStatisticsCollector>();
    collector.template add<T>(object);
    return QueryStatisticsSampler(collector.leaves().collector().sampler(), object.context());
}

/// Leaf statistics of every query in a record of the features repository; contexts holds one state's feature context per sample state.
/// Leaves empty in every sample are reported in warnings.
template<tyr::TaskKind Kind, typename T>
runir::kr::relational::expression::QueryStatistics collect_query_statistics(runir::kr::policy::RecordView<runir::kr::features::Repository, T> object,
                                                                            const urd::Store<urd::sequence<const runir::kr::features::Context<Kind>*>>& contexts,
                                                                            ygg::diagnostics::Warnings& warnings)
{
    auto sampler = query_statistics_sampler(object);
    for (auto* context : contexts)
        sampler.template add<Kind>(*context);
    return sampler.finish(warnings);
}

}  // namespace runir::kr::relational::outputs

#endif
