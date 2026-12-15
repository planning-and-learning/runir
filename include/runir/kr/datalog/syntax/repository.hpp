// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_REPOSITORY_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_REPOSITORY_HPP_

#include "runir/kr/datalog/syntax/view.hpp"
#include "yggdrasil/formalism/declarations.hpp"
#include "yggdrasil/formalism/symbol_context.hpp"

#include <cstddef>
#include <urd/config.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

namespace runir::kr::datalog
{
/// Interns Datalog records. Records are prepared by prepare_for_insert (construction.hpp) before insertion; children
/// precede their parents. Each repository has its own number.
class ProgramRepository : public ::ygg::formalism::SymbolContext<ProgramRepository, ProgramSymbolTypes>
{
    size_t m_index;

public:
    ProgramRepository();
    ~ProgramRepository();
    ProgramRepository(const ProgramRepository&) = delete;
    ProgramRepository& operator=(const ProgramRepository&) = delete;
    ProgramRepository(ProgramRepository&&) = delete;
    ProgramRepository& operator=(ProgramRepository&&) = delete;

    /// The repository's number, as urd's views ask of a context.
    [[nodiscard]] std::size_t layer() const noexcept { return m_index; }
};
}  // namespace runir::kr::datalog

// Its symbols' reads, finds and inserts instantiated once, where the library instantiates the repository (brokkr's
// include rule I7): a file that reads records through it completes none of its stores.
YGG_FORMALISM_SYMBOL_CONTEXT(extern, runir::kr::datalog::ProgramRepository, 5)

#endif
