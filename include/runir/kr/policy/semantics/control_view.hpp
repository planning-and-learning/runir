// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_CONTROL_VIEW_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_CONTROL_VIEW_HPP_

#include "runir/kr/policy/semantics/execution_data.hpp"

#include <urd/elements/view.hpp>

/// The views of the control records (no task kind): declared before any builder or view names one of their children.

/// Getters shared by the index, data and builder views of a module state (an activation): each child as its record or
/// builder holds it (a builder's: the variant of the views of its forms).
template<typename V>
struct urd::view_mixin<runir::kr::policy::ModuleState, V>
{
    auto mod() const noexcept { return member<&record_of<V>::mod>(*this); }

    auto memory_state() const noexcept { return member<&record_of<V>::memory_state>(*this); }

    auto registers() const noexcept { return member<&record_of<V>::registers>(*this); }

    auto arguments() const noexcept { return member<&record_of<V>::arguments>(*this); }

    /// Its concept histories: one per concept feature of an indexical module, none otherwise.
    auto histories() const noexcept { return member<&record_of<V>::histories>(*this); }
};

/// Getters shared by the views of a call stack frame: the suspended activation (its memory state the one to return to),
/// the call rule, its effect features' values at the call and its caller.
template<typename V>
struct urd::view_mixin<runir::kr::policy::CallStack, V>
{
    auto module_state() const noexcept { return member<&record_of<V>::module_state>(*this); }

    auto rule() const noexcept { return member<&record_of<V>::rule>(*this); }

    auto values() const noexcept { return member<&record_of<V>::values>(*this); }

    auto caller() const { return member<&record_of<V>::caller>(*this); }
};

/// Getters shared by the views of an activation's concept histories.
template<typename V>
struct urd::view_mixin<runir::kr::policy::Histories, V>
{
    auto concepts() const { return member<&record_of<V>::concepts>(*this); }
};

#endif
