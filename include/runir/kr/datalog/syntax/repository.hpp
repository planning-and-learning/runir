// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_REPOSITORY_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_REPOSITORY_HPP_

#include "runir/kr/datalog/syntax/view.hpp"
#include "yggdrasil/formalism/declarations.hpp"
#include "yggdrasil/formalism/symbol_context.hpp"
#include "yggdrasil/formalism/layer.hpp"
#include "yggdrasil/formalism/builder.hpp"
#include "yggdrasil/formalism/interning.hpp"

#include <boost/mp11.hpp>

#include <cstddef>
#include <urd/config.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

namespace runir::kr::datalog
{
/// Interns Datalog records. Records are prepared by prepare_for_insert (construction.hpp) before insertion; children
/// precede their parents. Each repository has its own number.
class Repository final : public ::ygg::formalism::SymbolContext<Repository, RepositoryTypes>
{
    using Base = ::ygg::formalism::SymbolContext<Repository, RepositoryTypes>;

    std::size_t m_index;

public:
    Repository() : Base(), m_index(ygg::next_layer()) { this->clear(); }
    ~Repository() = default;
    Repository(const Repository&) = delete;
    Repository& operator=(const Repository&) = delete;
    Repository(Repository&&) = delete;
    Repository& operator=(Repository&&) = delete;

    /// The repository's number, as urd's views ask of a context.
    [[nodiscard]] std::size_t layer() const noexcept { return m_index; }
};

/// Its builder types under a name of their own (yggdrasil's NamesList).
struct Builders : boost::mp11::mp_apply<::ygg::formalism::Builders, RepositoryTypes>
{
};

using Builder = ::ygg::formalism::BasicBuilderStorage<Repository, Builders>;

using ::ygg::formalism::checkout;

}  // namespace runir::kr::datalog

// Its symbols' reads, finds and inserts instantiated once, where the library instantiates the repository (brokkr's
// include rule I7): a file that reads records through it completes none of its stores.
YGG_FORMALISM_SYMBOL_CONTEXT(extern, runir::kr::datalog::Repository, 5)

#endif
