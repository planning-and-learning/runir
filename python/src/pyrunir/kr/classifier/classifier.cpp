// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/description_logic/conversions.hpp"
#include "pyrunir/kr/features/state_context.hpp"
#include "pyrunir/kr/relational/adaptors/optimization_bindings.hpp"
#include "pyrunir/kr/policy/conversions.hpp"
#include "pyrunir/module.hpp"
#include "runir/kr/classifier/declarations.hpp"

#include <runir/kr/datalog/adaptors/semantics/evaluation.hpp>
#include <runir/kr/measures/adaptors/semantics/evaluation.hpp>
#include <runir/kr/relational/adaptors/semantics/evaluation.hpp>
#include <runir/kr/indexicals/adaptors/semantics/evaluation.hpp>
#include <runir/kr/relational/syntax/repository.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/description_logic/semantics/denotation_repository.hpp>
#include <runir/kr/description_logic/semantics/state_evaluation_context.hpp>
#include <runir/kr/classifier/syntax/classifier_view.hpp>
#include <runir/kr/classifier/semantics/classify.hpp>
#include <runir/kr/classifier/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/classifier/syntax/syntactic_complexity.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::classifier
{

void bind_classifier(nb::module_& m)
{
    using namespace nb::literals;
    urd::python::bind_record<runir::kr::classifier::Classifier, runir::kr::policy::Repository>(m);
    runir::kr::python::bind_optimize<runir::kr::policy::Repository, ClassifierView>(m);
    m.def(
        "classify",
        [](const ClassifierView& classifier, runir::kr::python::StateContext<tyr::GroundTag>& context)
        { return runir::kr::classifier::classify<tyr::GroundTag>(classifier, context); },
        "classifier"_a,
        "context"_a);
    m.def(
        "classify",
        [](const ClassifierView& classifier, runir::kr::python::StateContext<tyr::LiftedTag>& context)
        { return runir::kr::classifier::classify<tyr::LiftedTag>(classifier, context); },
        "classifier"_a,
        "context"_a);
}

}  // namespace runir::kr::classifier
