// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_EXECUTION_VIEW_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_EXECUTION_VIEW_HPP_

#include "runir/kr/policy/semantics/control_view.hpp"
#include "runir/kr/policy/semantics/execution_builder.hpp"
#include "runir/kr/policy/semantics/execution_data.hpp"
#include "runir/kr/policy/semantics/execution_repository.hpp"
#include "runir/kr/policy/syntax/program_view.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <tyr/formalism/object_view.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <variant>
#include <yggdrasil/formalism/declarations.hpp>

/// Getters shared by the index, data and builder views of a program state, as for a module state. A builder may move
/// when search buffers grow; create a builder view only while its owner remains in place.
template<tyr::TaskKind Kind, typename V>
struct urd::view_mixin<runir::kr::policy::ProgramState<Kind>, V>
{
private:
    const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto state() const { return self().template member<&urd::record_of<V>::state>(); }

    auto module_state() const noexcept { return self().template member<&urd::record_of<V>::module_state>(); }

    /// Its call stack: its top frame, interned in either form (frames are never built).
    [[nodiscard]] std::optional<runir::kr::policy::CallStackView> call_stack() const
    {
        const auto frame = self().template member<&urd::record_of<V>::call_stack>();
        if (!frame.has_value())
            return std::nullopt;
        return urd::interned_view(*frame);
    }

    /// Its planning state, read: an interned program state's (registered, packed) unpacked; a built one's (always built:
    /// ExecutionStorage::store) its builder's view.
    auto planning_state() const
    {
        if constexpr (std::same_as<V, runir::kr::policy::ProgramStateView<Kind>>)
            return state().unpack();
        else
            return urd::built_view(state());
    }

    static constexpr auto functions() noexcept
    {
        // planning_state() of a stored program state (index_view): the planning state it reads, unpacked.
        if constexpr (std::same_as<V, runir::kr::policy::ProgramStateView<Kind>>)
            return urd::Functions<urd::function<"planning_state", &view_mixin::planning_state>> {};
        else
            return urd::Functions<> {};
    }
};

#endif
