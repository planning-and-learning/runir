// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_RELATIONAL_ADAPTORS_OPTIMIZATION_BINDINGS_HPP_
#define PYRUNIR_KR_RELATIONAL_ADAPTORS_OPTIMIZATION_BINDINGS_HPP_

#include "pyrunir/kr/features/state_context.hpp"

#include <nanobind/nanobind.h>
#include <nanobind/stl/vector.h>
#include <runir/kr/relational/adaptors/optimization/optimization.hpp>
#include <urd/python/sequences/sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/python/diagnostics.hpp>

namespace runir::kr::python
{

/// optimize(view, repository[, statistics]), collect_query_statistics(view, contexts) and query_statistics_sampler(view)
/// of any policy record view (a feature, a program, a module or a classifier): its relational features' queries, sampled
/// in states' feature contexts (GroundStateContext, LiftedStateContext).
template<typename Repository, typename View>
void bind_optimize(nanobind::module_& m)
{
    namespace nb = nanobind;
    using Statistics = runir::kr::relational::expression::QueryStatistics;
    m.def(
         "optimize",
         [](const View& view, Repository& repository) { return runir::kr::relational::adaptors::optimize(view, repository); },
         nb::arg("view"),
         nb::arg("repository"),
         nb::keep_alive<0, 2>())
        .def(
            "optimize",
            [](const View& view, Repository& repository, const Statistics& statistics) { return runir::kr::relational::adaptors::optimize(view, repository, statistics); },
            nb::arg("view"),
            nb::arg("repository"),
            nb::arg("statistics"),
            nb::keep_alive<0, 2>())
        .def(
            "collect_query_statistics",
            [](const View& view, const urd::Store<urd::sequence<StateContext<tyr::GroundTag>*>>& contexts)
            {
                auto warnings = ygg::diagnostics::Warnings();
                auto statistics = runir::kr::relational::adaptors::collect_query_statistics<tyr::GroundTag>(view, contexts, warnings);
                ygg::issue_warnings(warnings);
                return statistics;
            },
            nb::arg("view"),
            nb::arg("contexts"))
        .def(
            "collect_query_statistics",
            [](const View& view, const urd::Store<urd::sequence<StateContext<tyr::LiftedTag>*>>& contexts)
            {
                auto warnings = ygg::diagnostics::Warnings();
                auto statistics = runir::kr::relational::adaptors::collect_query_statistics<tyr::LiftedTag>(view, contexts, warnings);
                ygg::issue_warnings(warnings);
                return statistics;
            },
            nb::arg("view"),
            nb::arg("contexts"))
        .def("query_statistics_sampler", [](const View& view) { return runir::kr::relational::adaptors::query_statistics_sampler(view); }, nb::arg("view"));
}

}  // namespace runir::kr::python

#endif
