// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_DELTA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_DELTA_HPP_

#include "runir/kr/description_logic/semantics/incremental/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_view.hpp"
#include "runir/kr/description_logic/semantics/input_values.hpp"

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

/// `DeltaType` is Delta, which is defined below.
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

/// Changes to what evaluation reads: fluent and derived atoms, and the values of the inputs (per input, the elements
/// added and removed).
/// Calls, returns and backtracking across invocations require reinitializing
/// dynamic feature results from the destination context; task-static results stay reusable.
/// Static facts, the goal and object universe are also excluded as task constants.
/// Planning numeric values are not inputs of the current DL constructors;
/// this delta does not describe an entire planning or program state.
/// The task formalism repository must outlive the delta. State and input
/// buffers need not: each stored view identifies an immutable repository object.
struct Delta
{
    struct Values
    {
        urd::Store<urd::sequence<tyr::formalism::AtomView<tyr::GroundTag, tyr::formalism::FluentTag>>> fluent_atoms;
        urd::Store<urd::sequence<tyr::formalism::AtomView<tyr::GroundTag, tyr::formalism::DerivedTag>>> derived_atoms;
        template<CategoryTag Category>
        using InputChanges = urd::Store<urd::sequence<std::pair<InputIdentifier<Category>, DenotationElementView<Category>>>>;
        std::tuple<InputChanges<ConceptTag>, InputChanges<RoleTag>> inputs;

        template<CategoryTag Category>
        [[nodiscard]] const InputChanges<Category>& input_changes() const noexcept
        { return std::get<boost::mp11::mp_find<CategoryTags, Category>::value>(inputs); }

        template<CategoryTag Category>
        InputChanges<Category>& input_changes() noexcept
        { return std::get<boost::mp11::mp_find<CategoryTags, Category>::value>(inputs); }

        [[nodiscard]] bool empty() const noexcept
        {
            return fluent_atoms.empty() && derived_atoms.empty()
                   && std::apply([](const auto&... changes) { return (changes.empty() && ...); }, inputs);
        }

        void clear() noexcept
        {
            fluent_atoms.clear();
            derived_atoms.clear();
            std::apply([](auto&... changes) { (changes.clear(), ...); }, inputs);
        }
    };

    Values added;
    Values removed;

    /// Refill retained buffers with the atom changes between completed states.
    template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> Source, tyr::planning::StateBuilderViewConcept<Kind> Target>
    void assign(const Source& source, const Target& target)
    { detail::assign_atom_delta<Kind>(source, target, *this); }

    /// Refill retained buffers from completed states, including their derived atoms, and the values of their inputs.
    /// Both endpoints must belong to the same module invocation.
    template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> Source, tyr::planning::StateBuilderViewConcept<Kind> Target>
    void assign(const Source& source, const InputValues& source_inputs, const Target& target, const InputValues& target_inputs);

    /// Clear logical contents while retaining all owned buffers.
    void clear() noexcept
    {
        added.clear();
        removed.clear();
    }

    [[nodiscard]] bool empty() const noexcept
    {
        return added.empty() && removed.empty();
    }

    /// Undo uses the same payload with additions and removals exchanged.
    void reverse() noexcept { std::swap(added, removed); }
};

namespace detail
{
/// The changes of one category's inputs between two tables: per input, the elements only one side holds.
template<CategoryTag Category, typename Changes>
void assign_input_delta(const InputValues& source, const InputValues& target, Changes& removed, Changes& added)
{
    const auto& before = source.template values<Category>();
    const auto& after = target.template values<Category>();
    for (std::size_t i = 0; i < std::max(before.size(), after.size()); ++i)
    {
        const auto old_value = i < before.size() ? before[i] : std::nullopt;
        const auto new_value = i < after.size() ? after[i] : std::nullopt;
        if (old_value && new_value && old_value->index() == new_value->index() && &old_value->context() == &new_value->context())
            continue;
        const auto identifier = InputIdentifier<Category>(static_cast<ygg::uint_t>(i));
        const auto holds = [](const auto& value, const auto& element)
        {
            if constexpr (std::same_as<Category, ConceptTag>)
                return value->contains(element.index());
            else
                return value->contains(element.first.index(), element.second.index());
        };
        if (old_value)
            for (const auto element : old_value->views())
                if (!new_value || !holds(new_value, element))
                    removed.emplace_back(identifier, element);
        if (new_value)
            for (const auto element : new_value->views())
                if (!old_value || !holds(old_value, element))
                    added.emplace_back(identifier, element);
    }
}
}  // namespace detail

template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> Source, tyr::planning::StateBuilderViewConcept<Kind> Target>
void Delta::assign(const Source& source, const InputValues& source_inputs, const Target& target, const InputValues& target_inputs)
{
    detail::assign_atom_delta<Kind>(source, target, *this);
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, CategoryTags>>(
        [&]<typename Category>(boost::mp11::mp_identity<Category> /*category*/)
        {
            detail::assign_input_delta<Category>(source_inputs,
                                                 target_inputs,
                                                 removed.template input_changes<Category>(),
                                                 added.template input_changes<Category>());
        });
}

}  // namespace runir::kr::description_logic::semantics::incremental

#endif
