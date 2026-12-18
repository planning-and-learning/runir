// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_REPOSITORY_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_REPOSITORY_HPP_

#include "runir/kr/datalog/inputs/syntax/input_builder.hpp"
#include "runir/kr/datalog/inputs/syntax/input_view.hpp"
#include "runir/kr/datalog/outputs/declarations.hpp"
#include "runir/kr/datalog/outputs/syntax/feature_builder.hpp"
#include "runir/kr/datalog/outputs/syntax/feature_data.hpp"
#include "runir/kr/datalog/outputs/syntax/feature_view.hpp"
#include "runir/kr/datalog/syntax/aggregate_view.hpp"
#include "runir/kr/datalog/syntax/atom_view.hpp"
#include "runir/kr/datalog/syntax/program_view.hpp"
#include "runir/kr/datalog/syntax/relation_symbol_view.hpp"
#include "runir/kr/datalog/syntax/rule_view.hpp"
#include "runir/kr/features/declarations.hpp"
#include "yggdrasil/formalism/builder.hpp"
#include "yggdrasil/formalism/declarations.hpp"
#include "yggdrasil/formalism/interning.hpp"
#include "yggdrasil/formalism/layer.hpp"
#include "yggdrasil/formalism/symbol_context.hpp"

#include <boost/mp11.hpp>
#include <cstddef>
#include <stdexcept>
#include <urd/config.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

namespace runir::kr::datalog
{
/// Interns Datalog records. Records are prepared by prepare_for_insert (construction.hpp) before insertion; children
/// precede their parents. Each repository has its own number.
class Repository final : public ::ygg::formalism::SymbolContext<Repository, RepositoryTypes>
{
    using Base = ::ygg::formalism::SymbolContext<Repository, RepositoryTypes>;

    /// The features repository that owns it, which its inputs name features of (not owned); none for a program alone.
    const runir::kr::features::Repository* m_features = nullptr;
    std::size_t m_index;

public:
    /// For programs alone: their input slots read rows given to the evaluator, no input records.
    Repository() : Base(), m_index(ygg::next_layer()) { this->clear(); }

    explicit Repository(runir::kr::features::Repository& features) : Base(), m_features(&features), m_index(ygg::next_layer()) { this->clear(); }

    ~Repository() = default;
    Repository(const Repository&) = delete;
    Repository& operator=(const Repository&) = delete;
    Repository(Repository&&) = delete;
    Repository& operator=(Repository&&) = delete;

    /// The repository's number, as urd's views ask of a context.
    [[nodiscard]] std::size_t layer() const noexcept { return m_index; }

    /// The features repository that owns it: the one its inputs' features are viewed over.
    [[nodiscard]] const runir::kr::features::Repository& features() const
    {
        if (!m_features)
            throw std::logic_error("Datalog repository: an input's feature is read in a repository of programs alone.");
        return *m_features;
    }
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
YGG_FORMALISM_SYMBOL_CONTEXT(extern, runir::kr::datalog::Repository, 8)

#endif
