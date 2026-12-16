// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/features/semantics/values.hpp"

#include "runir/kr/description_logic/semantics/denotation_repository.hpp"


namespace runir::kr::features
{

// The DL denotations model the value concepts (checked here, where their repository is complete).
static_assert(ObjectSetConcept<runir::kr::description_logic::semantics::DenotationView<runir::kr::description_logic::ConceptTag>>);
static_assert(ObjectSetConcept<runir::kr::description_logic::semantics::DenotationBuilderView<runir::kr::description_logic::ConceptTag>>);
static_assert(ObjectPairSetConcept<runir::kr::description_logic::semantics::DenotationView<runir::kr::description_logic::RoleTag>>);
static_assert(ObjectPairSetConcept<runir::kr::description_logic::semantics::DenotationBuilderView<runir::kr::description_logic::RoleTag>>);
static_assert(ygg::RelationViewConcept<ygg::FreeRelationView, ygg::Schema>);
// A relation is read as elements as a DL denotation is.
static_assert(ObjectSetConcept<RelationElements<runir::kr::description_logic::ConceptTag, ygg::FreeRelationView>>);
static_assert(ObjectPairSetConcept<RelationElements<runir::kr::description_logic::RoleTag, ygg::FreeRelationBuilderView>>);

}  // namespace runir::kr::features
