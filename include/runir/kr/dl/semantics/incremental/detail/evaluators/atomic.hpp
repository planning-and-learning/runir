// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_EVALUATORS_ATOMIC_HPP_
#define RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_EVALUATORS_ATOMIC_HPP_

#include "runir/kr/dl/datas.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/semantics/detail/evaluation_helpers.hpp"
#include "runir/kr/dl/semantics/evaluation.hpp"
#include "runir/kr/dl/semantics/incremental/declarations.hpp"
#include "runir/kr/dl/semantics/incremental/delta.hpp"
#include "runir/kr/dl/semantics/incremental/detail/denotation_state.hpp"
#include "runir/kr/dl/semantics/state_evaluation_context.hpp"

#include <concepts>
#include <span>
#include <stdexcept>
#include <utility>
#include <yggdrasil/formalism/row_view.hpp>

namespace runir::kr::dl::semantics::incremental::detail
{

template<tyr::TaskKind Kind, CategoryTag Category, tyr::formalism::FactKind Fact>
struct AtomicEvaluator
{
    tyr::formalism::PredicateView<Fact> predicate;
    bool polarity = true;  ///< a Boolean atom's; a concept or role atom is the state's atoms of its predicate
    DenotationState<Category> value;

    explicit AtomicEvaluator(tyr::formalism::PredicateView<Fact> predicate_)
        requires ConceptOrRoleTag<Category>
        : predicate(predicate_)
    {
    }

    AtomicEvaluator(tyr::formalism::PredicateView<Fact> predicate_, bool polarity_)
        requires std::same_as<Category, BooleanTag>
        : predicate(predicate_), polarity(polarity_)
    {
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context& context)
    {
        if (!graph.repository().contains(predicate))
            throw std::invalid_argument("Incremental DL: predicate does not belong to the task repository.");
        if constexpr (std::same_as<Category, BooleanTag>)
        {
            bool present = false;
            for ([[maybe_unused]] const auto atom : context.get_state().atoms(predicate))
                present = true;
            value.set(present == polarity);
        }
        else
        {
            auto& builder = value.initialize(semantics::detail::num_objects<Kind>(context), graph.records(), graph.denotations());
            for (const auto atom : context.get_state().atoms(predicate))
            {
                const auto objects = atom.row().template get<urd::index<tyr::formalism::Object>>();
                if constexpr (std::same_as<Category, ConceptTag>)
                    builder.set(objects[0], true);
                else
                    builder.set(objects[0], objects[1], true);
            }
        }
    }

    void update(EvaluationGraph<Kind>&, const Delta& delta, runir::kr::database::Workspace&)
    {
        if constexpr (std::same_as<Fact, tyr::formalism::FluentTag>)
            update_atoms(delta.added.fluent_atoms, delta.removed.fluent_atoms);
        else
            update_atoms(delta.added.derived_atoms, delta.removed.derived_atoms);
    }

private:
    static DenotationElementView<Category> atom_element(tyr::formalism::AtomView<tyr::GroundTag, Fact> atom)
        requires ConceptOrRoleTag<Category>
    {
        const auto objects = atom.row().template resolve<tyr::formalism::Object>();
        if constexpr (std::same_as<Category, ConceptTag>)
            return objects[0];
        else
            return std::pair(objects[0], objects[1]);
    }

    void update_atoms(std::span<const tyr::formalism::AtomView<tyr::GroundTag, Fact>> added,
                      std::span<const tyr::formalism::AtomView<tyr::GroundTag, Fact>> removed)
    {
        // A Boolean atom has no element, so only the concept and role branches read the atom.
        const auto present = [&]([[maybe_unused]] auto atom)
        {
            if constexpr (std::same_as<Category, BooleanTag>)
                return value.get_value() == polarity;
            else
                return value.contains(atom_element(atom));
        };
        const auto change = [&]([[maybe_unused]] auto atom, bool is_present)
        {
            if constexpr (std::same_as<Category, BooleanTag>)
                value.set(is_present == polarity);
            else
                value.set(atom_element(atom), is_present);
        };
        for (const auto atom : added)
            if (atom.predicate() == predicate && present(atom))
                throw std::invalid_argument("Incremental DL: added atom is already present.");
        for (const auto atom : removed)
            if (atom.predicate() == predicate)
            {
                if (!present(atom))
                    throw std::invalid_argument("Incremental DL: removed atom is absent.");
                change(atom, false);
            }
        for (const auto atom : added)
            if (atom.predicate() == predicate)
                change(atom, true);
    }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

#endif
