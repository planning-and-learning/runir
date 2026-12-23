// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_SEMANTICS_INCREMENTAL_GENERIC_JOIN_HPP_
#define RUNIR_KR_RELATIONAL_SEMANTICS_INCREMENTAL_GENERIC_JOIN_HPP_

#include "runir/kr/relational/semantics/generic_join.hpp"
#include "runir/kr/relational/semantics/incremental/delta.hpp"
#include "runir/kr/relational/semantics/relation_view.hpp"

namespace runir::kr::relational::incremental
{
/// First-order join delta rules (Gupta et al., SIGMOD 1993, Section 4;
/// https://doi.org/10.1145/170035.170066), evaluated using Generic Join.
/// Owns a separate mutable trie for each input occurrence, including aliases.
/// All removals precede insertions, so full-join deltas are exact and disjoint.
/// This is incremental evaluation, not a dynamic worst-case optimality claim.
/// Invalid changes preserve state; mutation failures require initialize().
class GenericJoinEvaluator
{
    const urd::data<GenericJoinPlan>* m_plan;  ///< Borrowed (a pointer: no reference member): the plan outlives the evaluator.
    GenericJoinWorkspace m_workspace;
    relational::detail::GenericJoinTrie m_changed;
    urd::handle<ygg::FreeScratchRelation> m_result;
    features::incremental::Delta<features::RelationTag> m_delta;
    bool m_initialized = false;

    /// Applies changes that are known to be valid.
    template<RelationDeltaRange R>
    void apply(const R& changes)
    {
        m_initialized = false;
        m_delta.clear();
        // Added and removed views may have different types, so never select one with ?:.
        const auto apply_input = [&](size_t input, const auto& changed, bool removing)
        {
            if (changed.rows().empty())
                return;
            const auto& keys = m_plan->input_keys[input];
            auto& current = m_workspace.trie(input);
            m_changed.clear();
            for (const auto& held : changed.rows())
                ygg::with_values(held, [&](const auto& values) { m_changed.insert(values, keys); });
            m_workspace.append(removing ? *m_delta.removed : *m_delta.added, input, m_changed);
            for (const auto& held : changed.rows())
                ygg::with_values(held,
                                 [&](const auto& values)
                                 {
                                     if (removing)
                                         current.erase(values, keys);
                                     else
                                         current.insert(values, keys);
                                 });
        };
        for (size_t input = 0; input < m_plan->input_columns.size(); ++input)
        {
            const auto& [added, removed] = changes[input];
            apply_input(input, removed, true);
        }
        for (size_t input = 0; input < m_plan->input_columns.size(); ++input)
        {
            const auto& [added, removed] = changes[input];
            apply_input(input, added, false);
        }
        detail::apply_delta(m_delta, *m_result);
        m_initialized = true;
    }

    friend struct detail::NodeRules<QueryGenericJoinTag>;

public:
    /// Its relations are drawn from `scratch`, and its plan is borrowed; both must outlive it.
    GenericJoinEvaluator(ygg::FreeScratchRelations& scratch, const urd::data<GenericJoinPlan>& plan) :
        m_plan(&plan),
        m_workspace(*m_plan),
        m_result(scratch.draw(m_plan->output_columns)),
        m_delta(scratch, m_plan->output_columns)
    {
    }

    /// A temporary plan would not outlive the evaluator.
    GenericJoinEvaluator(ygg::FreeScratchRelations& scratch, urd::data<GenericJoinPlan>&& plan) = delete;

    template<RelationViewRange R>
    void initialize(const R& inputs)
    {
        if (std::ranges::size(inputs) != m_plan->input_columns.size())
            throw std::invalid_argument("Incremental generic join: wrong input count.");
        for (size_t input = 0; input < m_plan->input_columns.size(); ++input)
        {
            assert(std::ranges::equal(inputs[input].columns(), m_plan->input_columns[input]));
            detail::require_unaliased(inputs[input], *m_result, m_delta);
        }
        m_initialized = false;
        generic_join(inputs, *m_plan, *m_result, m_workspace);
        m_changed.clear();
        m_delta.clear();
        m_initialized = true;
    }

    /// Actual changes per input occurrence; swap added/removed in every slot to undo.
    /// Borrowed inputs must not alias this evaluator's result or previous delta;
    /// changes are validated before any mutation.
    template<RelationDeltaRange R>
    void update(const R& changes)
    {
        detail::require_initialized(m_initialized);
        if (std::ranges::size(changes) != m_plan->input_columns.size())
            throw std::invalid_argument("Incremental generic join: wrong input count.");
        for (size_t input = 0; input < m_plan->input_columns.size(); ++input)
        {
            detail::require_change(changes[input], m_plan->input_columns[input], *m_result, m_delta);
            const auto& [added, removed] = changes[input];
            const auto& keys = m_plan->input_keys[input];
            const auto& current = m_workspace.trie(input);
            const auto require_actual = [&](const auto& changed, bool removing)
            {
                for (const auto& held : changed.rows())
                    if (ygg::with_values(held, [&](const auto& values) { return current.contains(values, keys); }) != removing)
                        throw std::invalid_argument("Incremental generic join: change does not describe an actual input set change.");
            };
            require_actual(removed, true);
            require_actual(added, false);
        }
        apply(changes);
    }

    [[nodiscard]] ygg::FreeRelationBuilderView result() const&
    {
        detail::require_initialized(m_initialized);
        return m_result->view();
    }

    [[nodiscard]] ygg::FreeRelationBuilderView result() const&& = delete;

    [[nodiscard]] const features::incremental::Delta<features::RelationTag>& delta() const&
    {
        detail::require_initialized(m_initialized);
        return m_delta;
    }

    [[nodiscard]] const features::incremental::Delta<features::RelationTag>& delta() const&& = delete;

    [[nodiscard]] size_t memory_usage() const
    { return m_workspace.memory_usage() + m_changed.memory_usage() + urd::memory_usage(m_result->relation) + m_delta.memory_usage(); }
};
}  // namespace runir::kr::relational::incremental

#endif
