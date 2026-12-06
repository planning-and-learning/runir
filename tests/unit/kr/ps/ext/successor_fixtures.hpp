// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_TESTS_EXT_SUCCESSOR_FIXTURES_HPP_
#define RUNIR_TESTS_EXT_SUCCESSOR_FIXTURES_HPP_

#include <concepts>
#include <functional>
#include <runir/kr/ps/ext/detail/successor_expander_impl.hpp>
#include <tyr/planning/strategies/goal.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace runir::tests
{

template<tyr::TaskKind Kind>
auto collect_steps(
    kr::ps::ext::SuccessorExpander<Kind>& expander,
    kr::ps::ext::ProgramStateView<Kind> state,
    bool first_only = false,
    const std::function<bool()>& stop = [] { return false; })
{
    using Step = kr::ps::ProgramStep<kr::ExtFamilyTag, Kind>;
    using Expansion = std::variant<Step, kr::ps::ext::detail::Choice<kr::dl::ConceptTag>, kr::ps::ext::detail::Choice<kr::dl::RoleTag>>;
    auto statistics = kr::ps::ext::ProgramSearchStatistics {};
    auto expansions = urd::Store<urd::sequence<Expansion>> {};
    expander.for_each_successor(
        state,
        statistics,
        [&](auto expansion)
        {
            expansions.push_back(std::move(expansion));
            return !first_only;
        },
        stop);
    auto result = urd::Store<urd::sequence<Step>> {};
    for (auto& expansion : expansions)
        std::visit(
            [&](auto candidate)
            {
                if constexpr (std::same_as<decltype(candidate), Step>)
                    result.push_back(std::move(candidate));
                else if (candidate.exhausted())
                    result.push_back(expander.apply_choice(state, candidate, statistics));
                else
                    for (; !candidate.exhausted(); candidate.advance())
                        result.push_back(expander.apply_choice(state, candidate, statistics));
            },
            std::move(expansion));
    return result;
}

}

#endif
