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
private:
    const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto mod() const noexcept { return self().template member<&urd::record_of<V>::mod>(); }

    auto memory_state() const noexcept { return self().template member<&urd::record_of<V>::memory_state>(); }

    auto registers() const noexcept { return self().template member<&urd::record_of<V>::registers>(); }

    auto arguments() const noexcept { return self().template member<&urd::record_of<V>::arguments>(); }

    /// Its concept histories: one per concept feature of an indexical module, none otherwise.
    auto histories() const noexcept { return self().template member<&urd::record_of<V>::histories>(); }
};

/// Getters shared by the views of a call stack frame: the suspended activation (its memory state the one to return to),
/// the call rule, its effect features' values at the call and its caller.
template<typename V>
struct urd::view_mixin<runir::kr::policy::CallStack, V>
{
private:
    const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto module_state() const noexcept { return self().template member<&urd::record_of<V>::module_state>(); }

    auto rule() const noexcept { return self().template member<&urd::record_of<V>::rule>(); }

    auto values() const noexcept { return self().template member<&urd::record_of<V>::values>(); }

    auto caller() const { return self().template member<&urd::record_of<V>::caller>(); }
};

/// Getters shared by the views of an activation's concept histories.
template<typename V>
struct urd::view_mixin<runir::kr::policy::Histories, V>
{
private:
    const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto concepts() const { return self().template member<&urd::record_of<V>::concepts>(); }
};

#endif
