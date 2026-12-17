// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_SEMANTICS_CLASSIFY_HPP_
#define RUNIR_KR_CLASSIFIER_SEMANTICS_CLASSIFY_HPP_

#include "runir/kr/features/semantics/state_evaluation_context.hpp"
#include "runir/kr/features/semantics/evaluation.hpp"
#include "runir/kr/classifier/syntax/classifier_view.hpp"
#include "runir/kr/classifier/syntax/repository.hpp"

#include <tyr/planning/declarations.hpp>
#include <urd/elements/flat_containers.hpp>

namespace runir::kr::classifier
{

// Classify a state by evaluating each literal's boolean feature, then the DNF over the literals.
// The DNF is an OR over clauses of an AND over literals: an empty OR evaluates to false and an
// empty AND evaluates to true.
template<tyr::TaskKind Kind, typename C, runir::kr::features::StateEvaluationContextConcept<Kind> Context>
bool classify(urd::index_view<runir::kr::classifier::Classifier, C> classifier, Context& context)
{
    for (auto clause : classifier.clauses())
    {
        bool satisfied = true;
        for (auto literal : clause.literals())
        {
            const bool value = std::visit([&](auto feature) { return runir::kr::features::evaluate<Kind>(feature, context); }, literal.feature());
            if (literal.polarity() ? !value : value)
            {
                satisfied = false;
                break;
            }
        }
        if (satisfied)
            return true;
    }

    return false;
}

}  // namespace runir::kr::classifier

#endif
