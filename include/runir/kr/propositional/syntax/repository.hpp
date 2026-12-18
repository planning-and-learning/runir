// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_REPOSITORY_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_REPOSITORY_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/propositional/declarations.hpp"
#include "runir/kr/propositional/syntax/atom_builder.hpp"
#include "runir/kr/propositional/syntax/constant_builder.hpp"
#include "runir/kr/propositional/syntax/not_builder.hpp"
#include "runir/kr/propositional/syntax/binary_operator_builder.hpp"
#include "runir/kr/propositional/syntax/atom_data.hpp"
#include "runir/kr/propositional/syntax/constant_data.hpp"
#include "runir/kr/propositional/syntax/not_data.hpp"
#include "runir/kr/propositional/syntax/binary_operator_data.hpp"
#include "runir/kr/propositional/syntax/atom_view.hpp"
#include "runir/kr/propositional/syntax/constant_view.hpp"
#include "runir/kr/propositional/syntax/not_view.hpp"
#include "runir/kr/propositional/syntax/binary_operator_view.hpp"

#include <boost/mp11.hpp>
#include <cstddef>
#include <memory>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/repository.hpp>
#include <utility>
#include <yggdrasil/formalism/builder.hpp>
#include <yggdrasil/formalism/interning.hpp>
#include <yggdrasil/formalism/layer.hpp>
#include <yggdrasil/formalism/nested.hpp>
#include <yggdrasil/formalism/symbol_context.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

namespace runir::kr::propositional
{

/// The propositions, over the planning repository whose symbols their records refer to (nested, read only). Numbered by
/// ygg::next_layer(), the process-wide counter, so that no two contexts share a number.
class Repository final :
    public ygg::formalism::SymbolContext<Repository, RepositoryTypes>,
    public ygg::formalism::Nests<Repository, ygg::formalism::Nested<const tyr::formalism::Repository>>
{
    using Base = ygg::formalism::SymbolContext<Repository, RepositoryTypes>;
    using NestsBase = ygg::formalism::Nests<Repository, ygg::formalism::Nested<const tyr::formalism::Repository>>;

    /// The features repository that owns it, which its inputs name features of (not owned).
    const runir::kr::features::Repository* m_features;
    std::size_t m_index;

public:
    Repository(std::shared_ptr<const tyr::formalism::Repository> planning_repository, runir::kr::features::Repository& features) :
        Base(),
        NestsBase(std::move(planning_repository)),
        m_features(&features), m_index(ygg::next_layer())
    {
        this->clear();
    }

    Repository(const Repository&) = delete;
    Repository& operator=(const Repository&) = delete;
    Repository(Repository&&) = delete;
    Repository& operator=(Repository&&) = delete;
    ~Repository() = default;

    /// The repository's number, as urd's views ask of a context.
    [[nodiscard]] std::size_t layer() const noexcept { return m_index; }

    /// The features repository that owns it: the one its inputs' features are viewed over.
    [[nodiscard]] const runir::kr::features::Repository& features() const noexcept { return *m_features; }

    using Base::find;
    using Base::insert;
    using Base::view;
    using NestsBase::get;
    using NestsBase::pointer;
};

/// Its builder types under a name of their own (yggdrasil's NamesList).
struct Builders : boost::mp11::mp_apply<ygg::formalism::Builders, RepositoryTypes>
{
};

using Builder = ygg::formalism::BasicBuilderStorage<Repository, Builders>;

using ygg::formalism::checkout;

}  // namespace runir::kr::propositional

// Its symbols' reads, finds and inserts instantiated once, where the library instantiates the repository (brokkr's
// include rule I7): a file that reads records through it completes none of its stores.
YGG_FORMALISM_SYMBOL_CONTEXT(extern, runir::kr::propositional::Repository, 11)

#endif
