// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SEMANTICS_EVALUATION_DECL_HPP_
#define RUNIR_SEMANTICS_EVALUATION_DECL_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"

#include <tyr/planning/declarations.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>
#include <urd/elements/handle.hpp>
#include <yggdrasil/formalism/free_relations.hpp>
#include <yggdrasil/formalism/scratch_relation.hpp>

namespace runir::kr::description_logic::semantics
{

template<tyr::TaskKind Kind, CategoryTag Category, StateEvaluationContextConcept<Kind> Context>
auto evaluate_impl(ConstructorView<Category> constructor, Context& context) -> urd::handle<ygg::FreeScratchRelation>;

template<tyr::TaskKind Kind, typename Tag, StateEvaluationContextConcept<Kind> Context, typename C>
    requires ConceptConstructorTag<Tag>
auto evaluate_impl(urd::index_view<Concept<SemanticFamily, Tag>, C> constructor, Context& context) -> urd::handle<ygg::FreeScratchRelation>;

template<tyr::TaskKind Kind, typename Tag, StateEvaluationContextConcept<Kind> Context, typename C>
    requires RoleConstructorTag<Tag>
auto evaluate_impl(urd::index_view<Role<SemanticFamily, Tag>, C> constructor, Context& context) -> urd::handle<ygg::FreeScratchRelation>;

template<tyr::TaskKind Kind, CategoryTag Category, StateEvaluationContextConcept<Kind> Context>
auto evaluate(ConstructorView<Category> constructor, Context& context) -> ygg::FreeRelationBuilderView;
}

#endif
