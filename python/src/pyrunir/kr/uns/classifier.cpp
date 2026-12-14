// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/dl/conversions.hpp"
#include "pyrunir/kr/policy/dl/optimization_bindings.hpp"
#include "pyrunir/kr/policy/conversions.hpp"
#include "pyrunir/module.hpp"
#include "runir/kr/uns/declarations.hpp"

#include <runir/kr/datalog/syntax/query_repository.hpp>
#include <runir/kr/dl/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/state_evaluation_context.hpp>
#include <runir/kr/uns/classifier_view.hpp>
#include <runir/kr/uns/classify.hpp>
#include <runir/kr/uns/formatter.hpp>
#include <runir/kr/policy/repository.hpp>
#include <runir/kr/uns/syntactic_complexity.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::uns
{

void bind_classifier(nb::module_& m)
{
    using namespace nb::literals;
    urd::python::bind_record<runir::kr::uns::Classifier, runir::kr::policy::Repository>(m);
    runir::kr::python::bind_ps_optimize<runir::kr::policy::Repository, ClassifierView>(m);
    m.def(
        "classify",
        [](const ClassifierView& classifier, runir::kr::dl::semantics::StateEvaluationContext<tyr::GroundTag>& context)
        { return runir::kr::uns::classify<tyr::GroundTag>(classifier, context); },
        "classifier"_a,
        "context"_a);
    m.def(
        "classify",
        [](const ClassifierView& classifier, runir::kr::dl::semantics::StateEvaluationContext<tyr::LiftedTag>& context)
        { return runir::kr::uns::classify<tyr::LiftedTag>(classifier, context); },
        "classifier"_a,
        "context"_a);
}

}  // namespace runir::kr::uns
