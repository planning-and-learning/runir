// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DETAIL_SEARCH_STORAGE_HPP_
#define RUNIR_KR_POLICY_DETAIL_SEARCH_STORAGE_HPP_

#include "runir/kr/policy/detail/search_node.hpp"
#include "runir/kr/policy/program_executor_data.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <optional>
#include <urd/repr/maps/std_map.hpp>
#include <urd/repr/maps/unordered_flat_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/values/unordered_flat_set.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>

namespace runir::kr::policy::detail
{

/// What a search keeps of the states it reaches, by its memorization mode (ProgramSearchOptions::state_memorization):
/// ALL interns every admitted state (its retained view, the key of its node), keeps its first predecessor and every
/// admitted transition; CHOICE interns each Choose source and keys its combined result by repository identity; NONE
/// keeps nothing. Every admitted state consumes the search-work budget.
template<tyr::TaskKind Kind>
struct SearchStorage
{
    const ProgramSearchOptions<Kind>* options;
    StateMemorization memorization;
    SearchNodes<Kind> nodes;
    // Retains each admitted transition in discovery order, including parallel edges.
    urd::Store<urd::sequence<Predecessor<Kind>>> predecessors;
    urd::Store<urd::map<ProgramStateView<Kind>, SearchStatus>> memo;
    ygg::uint_t num_reached = 0;

    explicit SearchStorage(const ProgramSearchOptions<Kind>& options_) : options(&options_), memorization(options_.state_memorization) {}

    auto& node(ProgramStateView<Kind> state) { return get_or_create_search_node(state, nodes); }

    /// The state as ALL retains it (materialize(): interned); NONE and CHOICE retain none.
    std::optional<ProgramStateView<Kind>> retained(auto&& materialize)
    {
        if (memorization == StateMemorization::ALL)
            return materialize();
        return std::nullopt;
    }

    /// A Choose source's memo state: CHOICE interns it (materialize()); ALL memoizes every state on expansion already.
    std::optional<ProgramStateView<Kind>> choice_memo_state(auto&& materialize)
    {
        if (memorization == StateMemorization::CHOICE)
            return materialize();
        return std::nullopt;
    }

    bool admit(std::optional<ProgramStateView<Kind>> retained, urd::ViewOf<ProgramState<Kind>> auto state, auto&& classify)
    {
        if (!retained)
        {
            if (num_reached == options->max_num_states)
                return false;
            ++num_reached;
            return true;
        }
        auto& entry = node(*retained);
        if (entry.status != SearchStatus::NEW)
            return true;
        if (num_reached == options->max_num_states)
            return false;
        ++num_reached;
        entry.status = SearchStatus::DISCOVERED;
        const auto [goal, unsolvable] = classify(state);
        entry.is_goal = goal;
        entry.is_unsolvable = unsolvable;
        return true;
    }

    bool record_transition(std::optional<ProgramStateView<Kind>> source,
                           std::optional<ProgramStateView<Kind>> target,
                           urd::ViewOf<ProgramState<Kind>> auto target_state,
                           std::optional<tyr::formalism::ActionRowView> action,
                           std::optional<RuleVariantView> rule,
                           std::size_t choice_width,
                           auto&& classify)
    {
        if (!target)
            return admit(target, target_state, classify);
        URD_ASSUME(source.has_value());
        auto& entry = node(*target);
        const bool created = entry.status == SearchStatus::NEW;
        if (!admit(target, target_state, classify))
            return false;
        predecessors.push_back({ *source, *target, action, rule });
        if (created)
        {
            entry.parent_state = *source;
            entry.action = action;
            entry.choice_depth = node(*source).choice_depth + static_cast<ygg::uint_t>(choice_width > 1);
            entry.choice_width = std::max(node(*source).choice_width, choice_width);
        }
        return true;
    }

    std::optional<bool> completed(ProgramStateView<Kind> state)
    {
        auto status = SearchStatus::NEW;
        if (memorization == StateMemorization::ALL)
            status = node(state).status;
        else if (const auto found = memo.find(state); found != memo.end())
            status = found->second;
        assert(status != SearchStatus::ACTIVE && "Structurally terminating execution cannot have a back edge.");
        if (status == SearchStatus::SUCCESS || status == SearchStatus::FAILURE)
            return status == SearchStatus::SUCCESS;
        return std::nullopt;
    }

    auto classify(std::optional<ProgramStateView<Kind>> retained, urd::ViewOf<ProgramState<Kind>> auto state, auto&& classify)
    {
        if (!retained)
            return classify(state);
        const auto& entry = node(*retained);
        return std::pair(entry.is_goal, entry.is_unsolvable);
    }

    void record_flags(std::optional<ProgramStateView<Kind>> retained, const auto& path)
    {
        if (!retained)
            return;
        auto& entry = node(*retained);
        entry.is_deadend = path.is_deadend;
        entry.is_open = path.is_open;
    }

    void memorize(ProgramStateView<Kind> state)
    {
        if (memorization == StateMemorization::ALL)
            node(state).status = SearchStatus::ACTIVE;
        else
            memo.try_emplace(state, SearchStatus::ACTIVE);
    }

    void complete(ProgramStateView<Kind> state, bool succeeded)
    {
        const auto status = succeeded ? SearchStatus::SUCCESS : SearchStatus::FAILURE;
        if (memorization == StateMemorization::ALL)
            node(state).status = status;
        else
            memo.at(state) = status;
    }
};

}  // namespace runir::kr::policy::detail

#endif
