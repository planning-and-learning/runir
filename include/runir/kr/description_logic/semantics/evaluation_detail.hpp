// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_DETAIL_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_DETAIL_HPP_

/// Building blocks of the evaluator definitions, shared with the incremental evaluators.

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/inputs/semantics/denotations.hpp"
#include "runir/kr/description_logic/semantics/constructor_view.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_builder.hpp"
#include "runir/kr/description_logic/semantics/denotation_caches.hpp"
#include "runir/kr/description_logic/semantics/denotation_data.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/semantics/denotation_view.hpp"
#include "runir/kr/description_logic/semantics/evaluation_decl.hpp"
#include "runir/kr/description_logic/semantics/evaluation_workspace.hpp"
#include "runir/kr/description_logic/semantics/interning.hpp"

#include <algorithm>
#include <cassert>
#include <concepts>
#include <limits>
#include <runir/kr/relational/semantics/distance.hpp>
#include <stdexcept>
#include <type_traits>
#include <tyr/formalism/conjunctive_condition_view.hpp>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/repository.hpp>
#include <tyr/planning/states/state_builder.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/tasks/ground/task.hpp>
#include <tyr/planning/tasks/lifted/task.hpp>
#include <urd/elements/copy.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/slots/slots.hpp>
#include <urd/store.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>
#include <yggdrasil/formalism/copy.hpp>

namespace runir::kr::description_logic::semantics::detail
{

template<tyr::TaskKind Kind, StateEvaluationContextConcept<Kind> Context>
auto num_objects(const Context& context) noexcept -> ygg::uint_t
{
    const auto task = context.state().context().task()->task();
    return static_cast<ygg::uint_t>(task.num_objects());
}

/// An input's value in a context: the value of the feature bound to it (context.inputs()), as a DL denotation.
template<tyr::TaskKind Kind, CategoryTag Category, StateEvaluationContextConcept<Kind> Context>
auto input_denotation(runir::kr::features::InputIdentifier<runir::kr::features::RelationTag> identifier, Context& context) -> DenotationView<Category>
{
    return runir::kr::description_logic::inputs::as_denotation<Category>(context.inputs().value(identifier),
                                                                         context.builder(),
                                                                         context.denotation_repository(),
                                                                         num_objects<Kind>(context));
}

template<tyr::TaskKind Kind, StateEvaluationContextConcept<Kind> Context>
auto make_concept_builder(Context& context)
{ return context.builder().template builder<Denotation<ConceptTag>>(num_objects<Kind>(context)); }

template<tyr::TaskKind Kind, StateEvaluationContextConcept<Kind> Context>
auto make_role_builder(Context& context)
{ return context.builder().template builder<Denotation<RoleTag>>(num_objects<Kind>(context)); }

template<tyr::formalism::FactKind T>
auto object_index(tyr::formalism::AtomView<::tyr::GroundTag, T> atom, size_t position) -> urd::index<tyr::formalism::Object>
{ return atom.row().template get<urd::index<tyr::formalism::Object>>(position); }

template<tyr::TaskKind Kind, tyr::formalism::FactKind T, StateEvaluationContextConcept<Kind> Context, typename C>
void evaluate_atomic_state_concept(urd::index_view<Concept<SemanticFamily, AtomicStateTag<T>>, C> constructor,
                                   Context& context,
                                   urd::builder<Denotation<ConceptTag>, runir::kr::description_logic::semantics::DenotationRepository>& result)
{
    [[maybe_unused]] const auto num_objects = detail::num_objects<Kind>(context);
    auto bitset = result.get();

    const auto predicate = constructor.predicate();
    for (const auto atom : context.state().atoms(predicate))
    {
        const auto object = detail::object_index(atom, 0);
        assert(ygg::uint_t(object.value) < num_objects);
        bitset.set(ygg::uint_t(object.value));
    }
}

template<tyr::TaskKind Kind, tyr::formalism::FactKind T, StateEvaluationContextConcept<Kind> Context, typename C>
void evaluate_atomic_goal_concept(urd::index_view<Concept<SemanticFamily, AtomicGoalTag<T>>, C> constructor,
                                  Context& context,
                                  urd::builder<Denotation<ConceptTag>, runir::kr::description_logic::semantics::DenotationRepository>& result)
{
    [[maybe_unused]] const auto num_objects = detail::num_objects<Kind>(context);
    auto bitset = result.get();

    const auto predicate = constructor.predicate();
    for (const auto atom : context.state().context().task()->task().goal().template atoms<T>(constructor.polarity(), predicate))
    {
        const auto object = detail::object_index(atom, 0);
        assert(ygg::uint_t(object.value) < num_objects);
        bitset.set(ygg::uint_t(object.value));
    }
}

template<tyr::TaskKind Kind, tyr::formalism::FactKind T, StateEvaluationContextConcept<Kind> Context, typename C>
void evaluate_atomic_state_role(urd::index_view<Role<SemanticFamily, AtomicStateTag<T>>, C> constructor,
                                Context& context,
                                urd::builder<Denotation<RoleTag>, runir::kr::description_logic::semantics::DenotationRepository>& result)
{
    [[maybe_unused]] const auto num_objects = detail::num_objects<Kind>(context);

    const auto predicate = constructor.predicate();
    for (const auto atom : context.state().atoms(predicate))
    {
        const auto lhs = detail::object_index(atom, 0);
        const auto rhs = detail::object_index(atom, 1);
        assert(ygg::uint_t(lhs.value) < num_objects);
        assert(ygg::uint_t(rhs.value) < num_objects);
        result.get(lhs).set(ygg::uint_t(rhs.value));
    }
}

template<tyr::TaskKind Kind, tyr::formalism::FactKind T, StateEvaluationContextConcept<Kind> Context, typename C>
void evaluate_atomic_goal_role(urd::index_view<Role<SemanticFamily, AtomicGoalTag<T>>, C> constructor,
                               Context& context,
                               urd::builder<Denotation<RoleTag>, runir::kr::description_logic::semantics::DenotationRepository>& result)
{
    [[maybe_unused]] const auto num_objects = detail::num_objects<Kind>(context);

    const auto predicate = constructor.predicate();
    for (const auto atom : context.state().context().task()->task().goal().template atoms<T>(constructor.polarity(), predicate))
    {
        const auto lhs = detail::object_index(atom, 0);
        const auto rhs = detail::object_index(atom, 1);
        assert(ygg::uint_t(lhs.value) < num_objects);
        assert(ygg::uint_t(rhs.value) < num_objects);
        result.get(lhs).set(ygg::uint_t(rhs.value));
    }
}

}  // namespace runir::kr::description_logic::semantics::detail

#endif
