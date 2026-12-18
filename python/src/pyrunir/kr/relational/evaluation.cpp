// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/module.hpp"
#include "runir/kr/relational/optimization/optimization.hpp"
#include "runir/kr/relational/semantics/incremental/query.hpp"
#include "runir/kr/relational/semantics/query_evaluation.hpp"

#include <nanobind/stl/pair.h>
#include <nanobind/stl/vector.h>
#include <urd/python/sequences/sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>

namespace runir::kr::relational
{

namespace
{
using FullEvaluator = QueryEvaluator;
using IncrementalEvaluator = incremental::QueryEvaluator;

/// Binds the evaluator members for one input relation type.
template<typename Input>
void bind_inputs(nb::class_<FullEvaluator>& full, nb::class_<IncrementalEvaluator>& incremental, nb::module_& m)
{
    using Inputs = urd::Store<urd::sequence<Input>>;
    using Changes = urd::Store<urd::sequence<std::pair<Input, Input>>>;
    full.def("evaluate", &FullEvaluator::template evaluate<Inputs>, nb::arg("inputs"));
    incremental.def("initialize", &IncrementalEvaluator::template initialize<Inputs>, nb::arg("inputs"))
        .def("update", &IncrementalEvaluator::template update<Changes>, nb::arg("changes"), "One (added, removed) pair per input slot.");
    m.def("collect_statistics", &collect_statistics<Inputs>, nb::arg("inputs"));
}
}  // namespace

void bind_evaluation(nb::module_& m)
{
    auto full = nb::class_<FullEvaluator>(m,
                                          "QueryEvaluator",
                                          "Evaluate a compiled query DAG; its results are drawn from the scratch relations. Input relations are "
                                          "borrowed only during each call.");
    full.def(nb::init<ygg::FreeScratchRelations&, QueryPlan>(), nb::arg("scratch"), nb::arg("plan"), nb::keep_alive<1, 2>())
        .def(
            "result",
            [](const FullEvaluator& evaluator, size_t root) { return evaluator.result(root); },
            nb::arg("root") = 0,
            nb::keep_alive<0, 1>(),
            "Borrowed result; the next evaluate invalidates it.")
        .def("memory_usage", &FullEvaluator::memory_usage);

    auto incremental = nb::class_<IncrementalEvaluator>(m, "IncrementalQueryEvaluator", "Maintain a compiled query DAG and exact net root deltas.");
    incremental.def(nb::init<ygg::FreeScratchRelations&, QueryPlan>(), nb::arg("scratch"), nb::arg("plan"), nb::keep_alive<1, 2>())
        .def(
            "result",
            [](const IncrementalEvaluator& evaluator, size_t root) { return evaluator.result(root); },
            nb::arg("root") = 0,
            nb::keep_alive<0, 1>(),
            "Borrowed result; the next initialize or update invalidates it.")
        .def(
            "delta",
            [](const IncrementalEvaluator& evaluator, size_t root) -> const runir::kr::features::incremental::Delta<runir::kr::features::RelationTag>&
            { return evaluator.delta(root); },
            nb::arg("root") = 0,
            nb::rv_policy::reference_internal)
        .def("memory_usage", &IncrementalEvaluator::memory_usage);

    bind_inputs<ygg::FreeRelationBuilderView>(full, incremental, m);
    bind_inputs<ygg::FreeRelationView>(full, incremental, m);
}
}  // namespace runir::kr::relational
