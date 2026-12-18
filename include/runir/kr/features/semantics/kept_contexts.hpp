// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_KEPT_CONTEXTS_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_KEPT_CONTEXTS_HPP_

#include "runir/kr/features/semantics/relations.hpp"
#include "runir/kr/features/semantics/value_builder.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/states/atom_delta.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <type_traits>
#include <urd/elements/content.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/formalism/values.hpp>

namespace runir::kr::features
{

/// The two contexts an evaluator keeps (docs/evaluation/full-and-delta.rst, "Contexts" and "State changes"): its
/// current one and the one before, each as its identifier and copies of its state and scope (a state being built is
/// overwritten by the next candidate, so it is copied). It recognises a context equal to either (find), so that the
/// evaluator gives it the same identifier, and computes the atoms added and removed between the two (tyr's
/// compute_atom_delta) when a unit first asks, kept until the evaluator moves to another context.
template<tyr::TaskKind Kind>
class KeptContexts
{
public:
    using PlanningState = tyr::planning::SharedStateBuilderView<Kind>;

private:
    // Slot m_current holds the current context, the other slot the previous one.
    std::array<tyr::planning::StateBuilderHandle<Kind>, 2> m_states;
    std::array<std::optional<ValueRowBuilder>, 2> m_arguments;
    std::array<std::optional<ValueRowBuilder>, 2> m_registers;
    std::array<std::uint64_t, 2> m_identifiers {};  ///< 0: none.
    std::size_t m_current = 0;
    tyr::planning::AtomDelta m_changes;
    bool m_computed = false;  ///< Whether m_changes lead into the current context.
    const ValueRepository* m_values;

    static void copy_row(const std::optional<ValueRowRead>& row, std::optional<ValueRowBuilder>& kept)
    {
        if (!row)
            kept.reset();
        else
            assign_row(kept ? *kept : kept.emplace(), *row);
    }

    bool equal_row(const std::optional<ValueRowRead>& row, const std::optional<ValueRowBuilder>& kept) const
    {
        if (!row || !kept)
            return row.has_value() == kept.has_value();
        return urd::visit_view(*row, [&](const auto& form) { return urd::equal_content(urd::resolve(*kept, *m_values), form); });
    }

public:
    /// Keeps its two states in builders of the task's state repository; reads kept scope rows through its value
    /// repository.
    template<typename Task>
    explicit KeptContexts(Task& task) :
        m_states { task.search_context->state_repository->state_builder(), task.search_context->state_repository->state_builder() },
        m_values(&*task.value_repository)
    {
    }

    /// The context the evaluator read in before its current one (0: none).
    [[nodiscard]] std::uint64_t previous() const noexcept { return m_identifiers[1 - m_current]; }

    /// The kept context (current or previous) equal to one over `state` and the scope (same state content, same
    /// argument and register values), or 0.
    [[nodiscard]] std::uint64_t find(const PlanningState& state, const std::optional<ValueRowRead>& arguments, const std::optional<ValueRowRead>& registers) const
    {
        for (const auto slot : { m_current, 1 - m_current })
        {
            if (m_identifiers[slot] == 0)
                continue;
            const auto kept = urd::resolve(*m_states[slot], state.context());
            if (urd::equal_content(kept, state) && equal_row(arguments, m_arguments[slot]) && equal_row(registers, m_registers[slot]))
                return m_identifiers[slot];
        }
        return 0;
    }

    /// Makes `identifier` the current context: the current one becomes the previous one. Its state and scope are copied
    /// (find compares contexts against them in both modes). Returns whether the current context changed.
    bool enter(std::uint64_t identifier, const PlanningState& state, const std::optional<ValueRowRead>& arguments, const std::optional<ValueRowRead>& registers)
    {
        if (m_identifiers[m_current] == identifier)
            return false;
        m_current = 1 - m_current;
        m_computed = false;
        if (m_identifiers[m_current] == identifier)
            return true;
        m_identifiers[m_current] = identifier;
        m_states[m_current]->assign(state);
        copy_row(arguments, m_arguments[m_current]);
        copy_row(registers, m_registers[m_current]);
        return true;
    }

    /// The atoms added and removed from the previous context's state into `state`, the current context's, computed
    /// once. Throws where there is no previous context.
    const tyr::planning::AtomDelta& changes(const PlanningState& state)
    {
        if (m_computed)
            return m_changes;
        if (previous() == 0)
            throw std::logic_error("KeptContexts: there is no previous context.");
        tyr::planning::compute_atom_delta<Kind>(urd::resolve(*m_states[1 - m_current], state.context()), state, m_changes);
        m_computed = true;
        return m_changes;
    }
};

}  // namespace runir::kr::features

#endif
