// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_FEATURES_DL_OPTIMIZATION_BINDINGS_HPP_
#define PYRUNIR_KR_FEATURES_DL_OPTIMIZATION_BINDINGS_HPP_

#include "runir/kr/dl/syntax/datas.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/semantics/evaluation.hpp"
#include "runir/kr/dl/semantics/state_evaluation_context.hpp"

#include <nanobind/nanobind.h>
#include <nanobind/stl/vector.h>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/evaluation_storage.hpp>
#include <runir/kr/dl/semantics/register_values_view.hpp>
#include <runir/kr/features/dl/optimization/optimization.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <urd/python/sequences/sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>
#include <yggdrasil/python/diagnostics.hpp>

namespace runir::kr::python
{

/// optimize(view, repository[, statistics]), collect_query_statistics(view, contexts) and query_statistics_sampler(view)
/// of any policy record view: a feature, a program, a module or a classifier.
template<typename Repository, typename View>
void bind_ps_optimize(nanobind::module_& m)
{
    namespace nb = nanobind;
    using Statistics = runir::kr::dl::QueryStatistics;
    using GroundContext = runir::kr::dl::semantics::StateEvaluationContext<tyr::GroundTag>;
    using LiftedContext = runir::kr::dl::semantics::StateEvaluationContext<tyr::LiftedTag>;
    m.def(
         "optimize",
         [](const View& view, Repository& repository) { return runir::kr::features::dl::optimize(view, repository); },
         nb::arg("view"),
         nb::arg("repository"),
         nb::keep_alive<0, 2>())
        .def(
            "optimize",
            [](const View& view, Repository& repository, const Statistics& statistics) { return runir::kr::features::dl::optimize(view, repository, statistics); },
            nb::arg("view"),
            nb::arg("repository"),
            nb::arg("statistics"),
            nb::keep_alive<0, 2>())
        .def(
            "collect_query_statistics",
            [](const View& view, const urd::Store<urd::sequence<GroundContext*>>& contexts)
            {
                auto warnings = ygg::diagnostics::Warnings();
                auto statistics = runir::kr::features::dl::collect_query_statistics<tyr::GroundTag>(view, contexts, warnings);
                ygg::issue_warnings(warnings);
                return statistics;
            },
            nb::arg("view"),
            nb::arg("contexts"))
        .def(
            "collect_query_statistics",
            [](const View& view, const urd::Store<urd::sequence<LiftedContext*>>& contexts)
            {
                auto warnings = ygg::diagnostics::Warnings();
                auto statistics = runir::kr::features::dl::collect_query_statistics<tyr::LiftedTag>(view, contexts, warnings);
                ygg::issue_warnings(warnings);
                return statistics;
            },
            nb::arg("view"),
            nb::arg("contexts"))
        .def("query_statistics_sampler", [](const View& view) { return runir::kr::features::dl::query_statistics_sampler(view); }, nb::arg("view"));
}

}  // namespace runir::kr::python

#endif
