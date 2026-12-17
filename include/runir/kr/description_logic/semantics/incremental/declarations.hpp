// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_DECLARATIONS_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_DECLARATIONS_HPP_

#include "runir/kr/description_logic/semantics/declarations.hpp"

#include <urd/elements/flat_containers_decl.hpp>
#include <variant>

namespace runir::kr::description_logic::semantics::incremental
{

struct StateDelta;

/// Identifies a prepared result in its owning evaluation graph.
template<CategoryTag Category>
struct Evaluation
{
};

template<CategoryTag Category>
using EvaluationIndex = urd::index<Evaluation<Category>>;

/// Borrowed feature expression supplied when constructing a graph.
using EvaluationRoot =
    std::variant<ConstructorView<ConceptTag>, ConstructorView<RoleTag>>;

template<tyr::TaskKind Kind>
class EvaluationGraph;

namespace detail
{
template<tyr::TaskKind Kind>
class GraphBuilder;

template<tyr::TaskKind Kind, CategoryTag Category>
class FeatureNode;
}

}  // namespace runir::kr::description_logic::semantics::incremental

#endif
