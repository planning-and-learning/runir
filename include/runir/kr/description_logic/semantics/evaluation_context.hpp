// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_CONTEXT_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_CONTEXT_HPP_

#include "runir/kr/description_logic/semantics/evaluation.hpp"

#include <yggdrasil/formalism/free_relations.hpp>
#include <yggdrasil/formalism/relation_view_concepts.hpp>

namespace runir::kr::description_logic::semantics
{

/// Evaluate DL expressions without requiring their results to own or intern storage.
template<typename Context, typename Kind>
concept EvaluationContextConcept = tyr::TaskKind<Kind>
                                   && requires(Context& context,
                                               ConstructorView<ConceptTag> concept_,
                                               ConstructorView<RoleTag> role) {
                                          { evaluate<Kind>(concept_, context) } -> ygg::RelationViewConcept<ygg::Schema>;
                                          { evaluate<Kind>(role, context) } -> ygg::RelationViewConcept<ygg::Schema>;
                                      };

}  // namespace runir::kr::description_logic::semantics

#endif
