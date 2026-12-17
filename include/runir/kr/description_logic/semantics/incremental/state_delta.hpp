// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_STATE_DELTA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_STATE_DELTA_HPP_

#include "runir/kr/description_logic/semantics/incremental/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_view.hpp"
#include "runir/kr/features/semantics/input_values.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <tuple>
#include <utility>
#include <vector>

namespace runir::kr::description_logic::semantics::incremental
{

namespace detail
{
/// Appends the atoms of kind F true in `lhs` but not in `rhs`.
template<tyr::TaskKind Kind, tyr::formalism::FactKind F, tyr::planning::StateBuilderViewConcept<Kind> Lhs, tyr::planning::StateBuilderViewConcept<Kind> Rhs>
void append_only_in(const Lhs& lhs, const Rhs& rhs, urd::Store<urd::sequence<tyr::formalism::AtomView<tyr::GroundTag, F>>>& atoms)
{
    for (const auto atom : lhs.template atoms<F>())
        if (!rhs.test(atom))
            atoms.push_back(atom);
}

/// `DeltaType` is StateDelta, which is defined below.
template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> Source, tyr::planning::StateBuilderViewConcept<Kind> Target, typename DeltaType>
void assign_atom_delta(const Source& source, const Target& target, DeltaType& delta)
{
    if (&*source.context().task() != &*target.context().task())
        throw std::invalid_argument("Feature delta requires states from the same task.");
    delta.clear();
    append_only_in<Kind, tyr::formalism::FluentTag>(source, target, delta.removed.fluent_atoms);
    append_only_in<Kind, tyr::formalism::FluentTag>(target, source, delta.added.fluent_atoms);
    append_only_in<Kind, tyr::formalism::DerivedTag>(source, target, delta.removed.derived_atoms);
    append_only_in<Kind, tyr::formalism::DerivedTag>(target, source, delta.added.derived_atoms);
}
}  // namespace detail

/// Changes to what evaluation reads: fluent and derived atoms, and the inputs as the feature hub binds them (each its
/// bound feature's change).
/// Calls, returns and backtracking across invocations require reinitializing
/// dynamic feature results from the destination context; task-static results stay reusable.
/// Static facts, the goal and object universe are also excluded as task constants.
/// Planning numeric values are not inputs of the current DL constructors;
/// this delta does not describe an entire planning or program state.
/// The task formalism repository must outlive the delta. State and input
/// buffers need not: each stored view identifies an immutable repository object.
struct StateDelta
{
    struct Values
    {
        urd::Store<urd::sequence<tyr::formalism::AtomView<tyr::GroundTag, tyr::formalism::FluentTag>>> fluent_atoms;
        urd::Store<urd::sequence<tyr::formalism::AtomView<tyr::GroundTag, tyr::formalism::DerivedTag>>> derived_atoms;

        void clear() noexcept
        {
            fluent_atoms.clear();
            derived_atoms.clear();
        }
    };

    Values added;
    Values removed;
    /// The inputs bound in the state entered: an input node reads its feature's change there.
    const runir::kr::features::InputValues* inputs = nullptr;

    /// Refill retained buffers with the atom changes between completed states.
    template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> Source, tyr::planning::StateBuilderViewConcept<Kind> Target>
    void assign(const Source& source, const Target& target)
    { detail::assign_atom_delta<Kind>(source, target, *this); }

    /// Clear logical contents while retaining all owned buffers.
    void clear() noexcept
    {
        added.clear();
        removed.clear();
    }
};

}  // namespace runir::kr::description_logic::semantics::incremental

#endif
