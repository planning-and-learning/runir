// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_DETAIL_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_DETAIL_HPP_

/// Building blocks of the evaluator definitions, shared with the incremental evaluators.

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/constructor_view.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_caches.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/description_logic/semantics/evaluation_decl.hpp"
#include "runir/kr/description_logic/semantics/relations.hpp"

#include <algorithm>
#include <cassert>
#include <concepts>
#include <limits>
#include <runir/kr/relational/semantics/distance.hpp>
#include <runir/kr/relational/semantics/operations.hpp>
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

/// An input's value in a context: the value of the feature bound to it (context.inputs()), copied into a relation drawn
/// from the context's caches.
template<tyr::TaskKind Kind, ConceptOrRoleTag Category, StateEvaluationContextConcept<Kind> Context>
urd::handle<ygg::FreeScratchRelation> input_denotation(runir::kr::features::InputIdentifier<runir::kr::features::RelationTag> identifier, Context& context)
{
    auto result = draw<Category>(context.caches().scratch());
    std::visit([&](const auto& form) { runir::kr::relational::assign(*result, form); }, context.inputs().value(identifier));
    return result;
}

template<tyr::formalism::FactKind T>
auto object_index(tyr::formalism::AtomView<::tyr::GroundTag, T> atom, size_t position) -> Object
{ return atom.row().template get<Object>(position); }

/// The members a state's (or the goal's) atoms of a predicate give a concept or role, added to `result`.
template<ConceptOrRoleTag Category, typename Atoms>
void insert_atoms(Atoms&& atoms, ygg::FreeScratchRelation& result)
{
    for (const auto atom : atoms)
    {
        if constexpr (std::same_as<Category, ConceptTag>)
            insert(result, object_index(atom, 0));
        else
            insert(result, std::pair(object_index(atom, 0), object_index(atom, 1)));
    }
}

/// Whether `count` satisfies a number restriction's threshold.
template<typename Tag>
bool satisfies(std::size_t count, ygg::uint_t threshold)
{
    if constexpr (std::same_as<Tag, AtLeastNumberRestrictionTag> || std::same_as<Tag, QualifiedAtLeastNumberRestrictionTag>)
        return count >= threshold;
    else if constexpr (std::same_as<Tag, AtMostNumberRestrictionTag> || std::same_as<Tag, QualifiedAtMostNumberRestrictionTag>)
        return count <= threshold;
    else
    {
        static_assert(std::same_as<Tag, ExactNumberRestrictionTag> || std::same_as<Tag, QualifiedExactNumberRestrictionTag>);
        return count == threshold;
    }
}

/// Whether every target of `source` in `lhs` is one in `rhs` (equal: and as many).
template<ygg::RelationViewConcept<ygg::Schema> L, ygg::RelationViewConcept<ygg::Schema> R>
bool successors_included(const L& lhs, const R& rhs, Object source, bool equal)
{
    auto included = true;
    for_each_successor(lhs, source, [&](Object target) { included = included && contains(rhs, source, target); });
    return included && (!equal || count_successors(lhs, source) == count_successors(rhs, source));
}

}  // namespace runir::kr::description_logic::semantics::detail

#endif
