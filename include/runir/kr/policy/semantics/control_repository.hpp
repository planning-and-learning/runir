// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_CONTROL_REPOSITORY_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_CONTROL_REPOSITORY_HPP_

#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/semantics/execution_declarations.hpp"

#include <cassert>
#include <cstddef>
#include <memory>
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

/// The control records of one task (runir::kr::policy::ControlRepositoryTypes): those that hold
/// no planning state, so that they are the same whatever the task's kind, over the task's denotation and program
/// repositories.
class ControlRepository :
    public ygg::formalism::SymbolContext<ControlRepository, runir::kr::policy::ControlRepositoryTypes>,
    public ygg::formalism::Nests<ControlRepository, ygg::formalism::Nested<const runir::kr::policy::Repository, runir::kr::description_logic::semantics::DenotationRepository>>
{
    using Base = ygg::formalism::SymbolContext<ControlRepository, runir::kr::policy::ControlRepositoryTypes>;
    using NestsBase =
        ygg::formalism::Nests<ControlRepository, ygg::formalism::Nested<const runir::kr::policy::Repository, runir::kr::description_logic::semantics::DenotationRepository>>;
    using ProgramRepositoryPtr = std::shared_ptr<runir::kr::policy::Repository>;

private:
    std::size_t m_index;

public:
    /// Over the task's denotation repository (interned into: registers, call arguments) and program repository (read
    /// only). Numbered by ygg::next_layer(), the process-wide counter, so that no two contexts share a number.
    ControlRepository(runir::kr::description_logic::semantics::DenotationRepositoryPtr denotation_repository, ProgramRepositoryPtr program_repository) :
        Base(),
        NestsBase(std::move(program_repository), std::move(denotation_repository)),
        m_index(ygg::next_layer())
    {
    }

    ControlRepository(const ControlRepository&) = delete;
    ControlRepository& operator=(const ControlRepository&) = delete;
    ControlRepository(ControlRepository&&) = delete;
    ControlRepository& operator=(ControlRepository&&) = delete;
    ~ControlRepository() = default;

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
