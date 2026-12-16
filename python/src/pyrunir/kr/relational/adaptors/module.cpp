// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/relational/adaptors/module.hpp"

#include "pyrunir/kr/relational/adaptors/optimization_bindings.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/relational/adaptors/syntax/feature_view.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::relational::adaptors
{

void bind_module_definitions(nb::module_& m, runir::kr::features::RepositoryBinding& repository)
{
    using runir::kr::features::Repository;
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, boost::mp11::mp_transform<ConcreteFeature, Categories>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
        {
            urd::python::bind_record<T, Repository>(m);
            ygg::bind_insert<T>(repository);
        });

    using Statistics = runir::kr::relational::expression::QueryStatistics;
    nb::class_<Statistics>(m, "QueryStatistics")
        .def(nb::init<>())
        .def_rw("objects", &Statistics::objects)
        .def("num_leaves", [](const Statistics& statistics) { return statistics.leaves.size(); });
    // add(context) measures one sample state; its context may be dropped right after, bounding memory.
    nb::class_<QueryStatisticsSampler>(m, "QueryStatisticsSampler")
        .def("add", &QueryStatisticsSampler::template add<tyr::GroundTag, runir::kr::python::StateContext<tyr::GroundTag>>, nb::arg("context"))
        .def("add", &QueryStatisticsSampler::template add<tyr::LiftedTag, runir::kr::python::StateContext<tyr::LiftedTag>>, nb::arg("context"))
        .def("finish",
             [](const QueryStatisticsSampler& sampler)
             {
                 auto warnings = ygg::diagnostics::Warnings();
                 auto statistics = sampler.finish(warnings);
                 ygg::issue_warnings(warnings);
                 return statistics;
             });

    // A feature of any category: its queries optimized.
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, runir::kr::features::FeatureCategories>>(
        [&]<typename Category>(boost::mp11::mp_identity<Category> /*category*/)
        { runir::kr::python::bind_optimize<Repository, urd::index_view<runir::kr::features::Feature<Category>, Repository>>(m); });
}

}  // namespace runir::kr::relational::adaptors
