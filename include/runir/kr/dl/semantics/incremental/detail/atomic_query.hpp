// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_ATOMIC_QUERY_HPP_
#define RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_ATOMIC_QUERY_HPP_

#include "runir/kr/dl/datas.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/object_rows.hpp"
#include "runir/kr/dl/query_view.hpp"
#include "runir/kr/dl/semantics/evaluation.hpp"
#include "runir/kr/dl/semantics/state_evaluation_context.hpp"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <runir/kr/database/semantics/incremental/delta.hpp>
#include <runir/kr/database/semantics/incremental/join.hpp>
#include <runir/kr/database/semantics/incremental/projection.hpp>
#include <span>
#include <stdexcept>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace runir::kr::dl::semantics::incremental::detail
{

/// Maintains a dynamic predicate's complete tuples without repository publication.
/// The planning repository must outlive this evaluator. Results and row deltas
/// are borrowed until the next mutation; consume the delta before updating again.
/// Reinitialize dynamic evaluators on invocation changes, retaining task-static results.
/// After an initialization or update fails during mutation, initialize before reuse.
template<tyr::formalism::FactKind Fact>
    requires(std::same_as<Fact, tyr::formalism::FluentTag> || std::same_as<Fact, tyr::formalism::DerivedTag>)
class AtomicQueryEvaluator
{
    tyr::formalism::PredicateView<Fact> m_predicate;
    bool m_initialized = false;
    urd::handle<ygg::FreeScratchRelation> m_result;
    runir::kr::database::incremental::Delta m_delta;
    urd::Store<urd::sequence<ygg::Value>> m_row;

public:
    /// Its relations are drawn from `scratch`, which must outlive it.
    template<typename C>
    AtomicQueryEvaluator(ygg::FreeScratchRelations& scratch, urd::index_view<Query<AtomicStateTag<Fact>>, C> query);

    /// Replace the baseline from a completed state, retaining buffers and clearing the last delta.
    template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> State>
    void initialize(const State& state);

    /// Actual, disjoint atom changes from the initialized task. Other predicates are ignored.
    /// Additions must be absent and removals present in the current result.
    void update(std::span<const tyr::formalism::AtomView<tyr::GroundTag, Fact>> added, std::span<const tyr::formalism::AtomView<tyr::GroundTag, Fact>> removed);

    [[nodiscard]] ygg::FreeRelationBuilderView get_result() const& noexcept { return m_result->view(); }

    [[nodiscard]] ygg::FreeRelationBuilderView get_result() const&& = delete;

    [[nodiscard]] const runir::kr::database::incremental::Delta& get_delta() const& noexcept { return m_delta; }

    [[nodiscard]] const runir::kr::database::incremental::Delta& get_delta() const&& = delete;
};

template<tyr::formalism::FactKind Fact>
    requires(std::same_as<Fact, tyr::formalism::FluentTag> || std::same_as<Fact, tyr::formalism::DerivedTag>)
template<typename C>
AtomicQueryEvaluator<Fact>::AtomicQueryEvaluator(ygg::FreeScratchRelations& scratch, urd::index_view<Query<AtomicStateTag<Fact>>, C> query) :
    m_predicate(query.predicate()),
    m_result(scratch.draw(query.schema())),
    m_delta(scratch, query.schema())
{
}

template<tyr::formalism::FactKind Fact>
    requires(std::same_as<Fact, tyr::formalism::FluentTag> || std::same_as<Fact, tyr::formalism::DerivedTag>)
template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> State>
void AtomicQueryEvaluator<Fact>::initialize(const State& state)
{
    if (!state.formalism_repository()->contains(m_predicate))
        throw std::invalid_argument("Incremental atomic query: predicate does not belong to the task repository.");
    m_initialized = false;
    m_result->clear();
    m_delta.clear();
    for (const auto atom : state.atoms(m_predicate))
        m_result->insert(encode_object_row(atom.row().values(), m_row));
    m_initialized = true;
}

template<tyr::formalism::FactKind Fact>
    requires(std::same_as<Fact, tyr::formalism::FluentTag> || std::same_as<Fact, tyr::formalism::DerivedTag>)
void AtomicQueryEvaluator<Fact>::update(std::span<const tyr::formalism::AtomView<tyr::GroundTag, Fact>> added,
                                        std::span<const tyr::formalism::AtomView<tyr::GroundTag, Fact>> removed)
{
    if (!std::exchange(m_initialized, false))
        throw std::logic_error("Incremental atomic query: initialize before updating.");
    m_delta.clear();

    // Check additions against the original result, so an atom cannot occur on both sides.
    for (const auto atom : added)
    {
        if (atom.predicate() != m_predicate)
            continue;
        const auto row = encode_object_row(atom.row().values(), m_row);
        if (m_result->view().contains(row))
            throw std::invalid_argument("Incremental atomic query: added atom is already present.");
        m_delta.added->insert(row);
    }
    for (const auto atom : removed)
    {
        if (atom.predicate() != m_predicate)
            continue;
        const auto row = encode_object_row(atom.row().values(), m_row);
        if (!m_result->erase(row))
            throw std::invalid_argument("Incremental atomic query: removed atom is absent.");
        m_delta.removed->insert(row);
    }
    const auto added_rows = m_delta.added->view();
    for (size_t i = 0; i < added_rows.rows().size(); ++i)
        ygg::with_values(added_rows.row(i), [this](const auto& values) { m_result->insert(values); });
    m_initialized = true;
}

}  // namespace runir::kr::dl::semantics::incremental::detail

#endif
