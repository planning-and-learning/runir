// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_ICP_DETAIL_SEARCH_NODE_HPP_
#define RUNIR_KR_PS_ICP_DETAIL_SEARCH_NODE_HPP_

#include "runir/kr/ps/icp/execution_view.hpp"
#include "runir/kr/ps/rule_variant_view.hpp"

#include <cstddef>
#include <optional>
#include <tyr/formalism/declarations.hpp>
#include <yggdrasil/formalism/row_view.hpp>

namespace runir::kr::ps::icp::detail
{

template<tyr::TaskKind Kind>
struct SearchNode
{
    ProgramStateView<Kind> state;
    std::optional<std::size_t> parent;
    std::optional<tyr::formalism::ActionRowView> action;
    bool is_goal = false;
    bool is_unsolvable = false;
    bool is_deadend = false;
    bool is_open = false;
};

struct Predecessor
{
    std::size_t source = 0;
    std::size_t target = 0;
    std::optional<tyr::formalism::ActionRowView> action;
    std::optional<RuleVariantView> rule;
};

}  // namespace runir::kr::ps::icp::detail

#endif
