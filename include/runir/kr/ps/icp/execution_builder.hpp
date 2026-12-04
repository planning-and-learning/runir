// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_ICP_EXECUTION_BUILDER_HPP_
#define RUNIR_KR_PS_ICP_EXECUTION_BUILDER_HPP_

#include "runir/kr/dl/semantics/declarations.hpp"
#include "runir/kr/dl/semantics/denotation_repository.hpp"
#include "runir/kr/ps/control_repository.hpp"
#include "runir/kr/ps/icp/control_view.hpp"
#include "runir/kr/ps/icp/execution_data.hpp"
#include "runir/kr/ps/icp/execution_view.hpp"
#include "runir/kr/ps/icp/repository.hpp"

#include <optional>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <urd/elements/pack.hpp>
#include <urd/elements/children.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Histories: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::ps::icp::Histories, C>
{
    urd::key<runir::kr::ps::icp::Histories> index;
    std::vector<urd::child<runir::kr::dl::semantics::Denotation<runir::kr::dl::ConceptTag>, ::runir::kr::dl::semantics::DenotationRepository>>
        concepts;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"concepts", &builder::concepts>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::concepts> {}; }
};

/// The builder of ProgramState: its record's members, each the counterpart of its record's.
template<tyr::TaskKind Kind, typename C>
struct builder<runir::kr::ps::icp::ProgramState<Kind>, C>
{
    urd::key<runir::kr::ps::icp::ProgramState<Kind>> index;
    urd::child<runir::kr::ps::icp::Program, ::runir::kr::ps::icp::Repository> program;
    urd::child<runir::kr::ps::MemoryState<runir::kr::IcpFamilyTag>, ::runir::kr::ps::icp::Repository> memory_state;
    urd::child<runir::kr::dl::semantics::RegisterValues, ::runir::kr::dl::semantics::DenotationRepository> registers;
    urd::child<runir::kr::ps::icp::Histories, ::runir::kr::ps::icp::ControlRepository> histories;
    urd::child<tyr::planning::State<Kind>, ::tyr::planning::StateRepository<Kind>> state;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"program", &builder::program>,
                           urd::field<"memory_state", &builder::memory_state>,
                           urd::field<"registers", &builder::registers>,
                           urd::field<"histories", &builder::histories>,
                           urd::field<"state", &builder::state>> {};
    }

    static constexpr auto identifying_members() noexcept
    { return urd::Members<&builder::program, &builder::memory_state, &builder::registers, &builder::histories, &builder::state> {}; }
};

}  // namespace urd

#endif
