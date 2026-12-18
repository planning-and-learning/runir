// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/relational/outputs/module.hpp"

#include "pyrunir/kr/relational/outputs/optimization_bindings.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/relational/outputs/syntax/feature_view.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::relational::outputs
{

void bind_module_definitions(nb::module_& m)
{
    // Its concrete features (and output records), records of its own repository.
    auto repository = nb::borrow<nb::class_<runir::kr::relational::expression::Repository>>(nb::type<runir::kr::relational::expression::Repository>());
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, boost::mp11::mp_transform<ConcreteFeature, Categories>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
        {
            urd::python::bind_record<T, runir::kr::relational::expression::Repository>(m);
            ygg::bind_insert<T>(repository);
        });

    using Statistics = runir::kr::relational::expression::QueryStatistics;
    nb::class_<Statistics>(m, "QueryStatistics")
        .def(nb::init<>())
        .def_rw("objects", &Statistics::objects)
        .def("num_leaves", [](const Statistics& statistics) { return statistics.leaves.size(); });
    // add(context) measures one sample state; its context may be dropped right after, bounding memory.
    nb::class_<QueryStatisticsSampler>(m, "QueryStatisticsSampler")
        .def("add", &QueryStatisticsSampler::template add<tyr::GroundTag>, nb::arg("context"))
        .def("add", &QueryStatisticsSampler::template add<tyr::LiftedTag>, nb::arg("context"))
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
        { runir::kr::python::bind_optimize<runir::kr::features::Repository, runir::kr::features::FeatureView<Category>>(m); });
}

}  // namespace runir::kr::relational::outputs
