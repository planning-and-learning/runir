// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_MEMORY_STATE_BUILDER_HPP_
#define RUNIR_KR_POLICY_SYNTAX_MEMORY_STATE_BUILDER_HPP_

#include "runir/kr/policy/syntax/memory_state_data.hpp"
#include "runir/kr/policy/syntax/memory_state_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of MemoryState: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::MemoryState, C>
{
    urd::key<runir::kr::policy::MemoryState> index;
    urd::flat_string name;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"name", &builder::name>> {}; }
};

}  // namespace urd

#endif
