// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_PROGRAM_PROOF_GRAPH_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_PROGRAM_PROOF_GRAPH_HPP_

#include "runir/datasets/graph_types.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/semantics/execution_declarations.hpp"
#include "runir/kr/policy/syntax/rule_variant_view.hpp"

#include <cista/containers/optional.h>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/repository.hpp>
#include <tyr/planning/declarations.hpp>
#include <urd/elements/concepts.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/graphs/csr_graph.hpp>
#include <utility>
#include <yggdrasil/formalism/row_view.hpp>

namespace urd
{
template<tyr::TaskKind Kind>
struct data<runir::kr::policy::ProgramProofVertexLabel<Kind>>
{
    runir::kr::policy::ProgramStateView<Kind> program_state;
    bool is_initial {};
    bool is_goal {};
    bool is_alive {};
    bool is_unsolvable {};

    data() = default;

    data(runir::kr::policy::ProgramStateView<Kind> program_state_, bool is_initial_, bool is_goal_, bool is_alive_, bool is_unsolvable_) noexcept :
        program_state(program_state_),
        is_initial(is_initial_),
        is_goal(is_goal_),
        is_alive(is_alive_),
        is_unsolvable(is_unsolvable_)
    {
    }

    static constexpr bool copyable() noexcept
    {
        static_assert(std::is_trivially_copyable_v<data>, "a copyable record is trivially copyable");
        return true;
    }

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"program_state", &data::program_state>,
                           urd::field<"is_initial", &data::is_initial>,
                           urd::field<"is_goal", &data::is_goal>,
                           urd::field<"is_alive", &data::is_alive>,
                           urd::field<"is_unsolvable", &data::is_unsolvable>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }
};

template<>
struct data<runir::kr::policy::ProgramProofEdgeLabel>
{
    urd::flat_optional<tyr::formalism::ActionRowView> action;
    urd::flat_optional<runir::kr::policy::RuleVariantView> rule;

    data() = default;

    data(urd::flat_optional<tyr::formalism::ActionRowView> action_, urd::flat_optional<runir::kr::policy::RuleVariantView> rule_) noexcept :
        action(action_),
        rule(rule_)
    {
    }

    static constexpr bool copyable() noexcept
    {
        static_assert(std::is_trivially_copyable_v<data>, "a copyable record is trivially copyable");
        return true;
    }

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"action", &data::action>, urd::field<"rule", &data::rule>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }
};
}  // namespace urd

namespace runir::kr::policy
{

/// The program states a program's proof search reached and the transitions it took: a frozen graph, each labelled.
template<tyr::TaskKind Kind>
using ProgramProofGraph = urd::Store<urd::graph<VertexIndex, urd::data<ProgramProofEdgeLabel>, urd::data<ProgramProofVertexLabel<Kind>>>, urd::frozen>;

}  // namespace runir::kr::policy

#endif
