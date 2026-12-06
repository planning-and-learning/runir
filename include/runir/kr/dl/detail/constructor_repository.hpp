// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_DETAIL_CONSTRUCTOR_REPOSITORY_HPP_
#define RUNIR_KR_DL_DETAIL_CONSTRUCTOR_REPOSITORY_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "tyr/formalism/repository.hpp"

#include <boost/mp11.hpp>
#include <cassert>
#include <memory>
#include <runir/kr/database/datalog/repository.hpp>
#include <tyr/formalism/declarations.hpp>
#include <urd/config.hpp>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <yggdrasil/formalism/layer.hpp>
#include <yggdrasil/formalism/nested.hpp>
#include <yggdrasil/formalism/symbol_context.hpp>

namespace runir::kr::dl::detail
{

/// Constructors, over the planning repository whose symbols their records refer to (nested, read only). Derived is the
/// repository's own class (ConstructorRepository of dl, grammar and cnf_grammar): the context of its records' views and
/// builders, so that their names spell its name instead of every one of its RepositoryTypes.
template<typename Derived, typename RepositoryTypes>
class BasicConstructorRepository :
    public ygg::formalism::SymbolContext<Derived, RepositoryTypes>,
    public ygg::formalism::Nests<Derived, ygg::formalism::Nested<const tyr::formalism::Repository>>
{
    using Base = ygg::formalism::SymbolContext<Derived, RepositoryTypes>;
    using NestsBase = ygg::formalism::Nests<Derived, ygg::formalism::Nested<const tyr::formalism::Repository>>;

private:
    /// The rules of the repository's DatalogPrograms.
    std::unique_ptr<runir::kr::database::datalog::DatalogRepository> m_datalog_repository;
    size_t m_index;

    /// Constructed only as its Derived, which forwards to it (a CRTP base, not a class of its own).
    friend Derived;

    /// Over the planning repository whose symbols its records refer to. Numbered by ygg::next_layer(), the process-wide
    /// counter, so that no two contexts share a number.
    explicit BasicConstructorRepository(std::shared_ptr<const tyr::formalism::Repository> planning_repository) :
        Base(),
        NestsBase(std::move(planning_repository)),
        m_datalog_repository(std::make_unique<runir::kr::database::datalog::DatalogRepository>()),
        m_index(ygg::next_layer())
    { this->clear(); }

public:
    BasicConstructorRepository(const BasicConstructorRepository&) = delete;
    BasicConstructorRepository& operator=(const BasicConstructorRepository&) = delete;
    BasicConstructorRepository(BasicConstructorRepository&&) = delete;
    BasicConstructorRepository& operator=(BasicConstructorRepository&&) = delete;
    ~BasicConstructorRepository() = default;

    /// The repository's number, as urd's views ask of a context.
    [[nodiscard]] std::size_t layer() const noexcept { return m_index; }

    [[nodiscard]] const runir::kr::database::datalog::DatalogRepository& get_datalog_repository() const noexcept { return *m_datalog_repository; }

    [[nodiscard]] runir::kr::database::datalog::DatalogRepository& get_datalog_repository() noexcept { return *m_datalog_repository; }

    using Base::find;
    using Base::insert;
    using Base::view;
    using NestsBase::get;
    using NestsBase::get_ptr;
};

}  // namespace runir::kr::dl::detail

#endif
