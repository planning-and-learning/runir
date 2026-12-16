// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_EXECUTION_REPOSITORY_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_EXECUTION_REPOSITORY_HPP_

#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/policy/semantics/control_repository.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/semantics/execution_declarations.hpp"

#include <cassert>
#include <concepts>
#include <cstddef>
#include <memory>
#include <tyr/planning/declarations.hpp>
#include <urd/config.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/elements/pack.hpp>
#include <urd/elements/view.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>
#include <yggdrasil/formalism/builder.hpp>
#include <yggdrasil/formalism/interning.hpp>
#include <yggdrasil/formalism/layer.hpp>
#include <yggdrasil/formalism/nested.hpp>
#include <yggdrasil/formalism/symbol_context.hpp>

namespace runir::kr::policy
{

/// The program states of one task of kind Kind: the execution records over the task's
/// state repository and its control repository (and, through it, the task's denotation and program repositories).
template<tyr::TaskKind Kind>
class ExecutionRepository :
    public ygg::formalism::SymbolContext<ExecutionRepository<Kind>, runir::kr::policy::ExecutionRepositoryTypes<Kind>>,
    public ygg::formalism::Nests<ExecutionRepository<Kind>, ygg::formalism::Nested<tyr::planning::StateRepository<Kind>, ControlRepository>>
{
    using Base = ygg::formalism::SymbolContext<ExecutionRepository<Kind>, runir::kr::policy::ExecutionRepositoryTypes<Kind>>;
    using NestsBase =
        ygg::formalism::Nests<ExecutionRepository<Kind>, ygg::formalism::Nested<tyr::planning::StateRepository<Kind>, ControlRepository>>;

private:
    std::size_t m_index;

public:
    /// Over the task's state and control repositories (both interned into: a planning state built for a program state,
    /// and through the control repository its records and the denotations). Numbered by ygg::next_layer(), the
    /// process-wide counter, so that no two contexts share a number.
    ExecutionRepository(tyr::planning::StateRepositoryPtr<Kind> state_repository, ControlRepositoryPtr control_repository) :
        Base(),
        NestsBase(std::move(state_repository), std::move(control_repository)),
        m_index(ygg::next_layer())
    {
    }

    ExecutionRepository(const ExecutionRepository&) = delete;
    ExecutionRepository& operator=(const ExecutionRepository&) = delete;
    ExecutionRepository(ExecutionRepository&&) = delete;
    ExecutionRepository& operator=(ExecutionRepository&&) = delete;
    ~ExecutionRepository() = default;

    /// The repository's number, as urd's views ask of a context.
    [[nodiscard]] std::size_t layer() const noexcept { return m_index; }

    using Base::find;
    using Base::insert;
    using Base::view;
    using NestsBase::get;
    using NestsBase::pointer;
};

}  // namespace runir::kr::policy

#endif
