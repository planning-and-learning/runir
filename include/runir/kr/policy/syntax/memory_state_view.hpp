// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_MEMORY_STATE_VIEW_HPP_
#define RUNIR_KR_POLICY_SYNTAX_MEMORY_STATE_VIEW_HPP_

#include "runir/kr/policy/syntax/memory_state_data.hpp"

#include <tuple>
#include <yggdrasil/formalism/declarations.hpp>

template<typename V>
struct urd::view_mixin<runir::kr::policy::MemoryState, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    const auto& name() const noexcept { return self().template member<&urd::record_of<V>::name>(); }
};

#endif
