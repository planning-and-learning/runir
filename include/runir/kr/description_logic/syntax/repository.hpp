// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_REPOSITORY_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_REPOSITORY_HPP_

#include "runir/kr/description_logic/outputs/declarations.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_builder.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_data.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_view.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/description_logic/syntax/canonicalization.hpp"
#include "runir/kr/description_logic/syntax/concept_builder.hpp"
#include "runir/kr/description_logic/syntax/construction.hpp"
#include "runir/kr/description_logic/syntax/constructor_builder.hpp"
#include "runir/kr/description_logic/syntax/datas.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/inputs/syntax/input_builder.hpp"
#include "runir/kr/description_logic/inputs/syntax/input_view.hpp"
#include "runir/kr/description_logic/syntax/role_builder.hpp"
#include "runir/kr/description_logic/semantics/constructor_view.hpp"

#include <boost/mp11.hpp>
#include <memory>
#include <tyr/formalism/repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <yggdrasil/formalism/builder.hpp>
#include <yggdrasil/formalism/interning.hpp>
#include <yggdrasil/formalism/layer.hpp>
#include <yggdrasil/formalism/nested.hpp>
#include <yggdrasil/formalism/symbol_context.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

namespace runir::kr::description_logic
{

/// The DL constructors (concepts, roles, inputs), over the planning repository whose symbols their records refer to (nested, read only). Numbered by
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

}

// Its symbols' reads, finds and inserts instantiated once, where the library instantiates the repository (brokkr's
// include rule I7): a file that reads records through it completes none of its stores.
YGG_FORMALISM_SYMBOL_CONTEXT(extern, runir::kr::description_logic::Repository, 35)

#endif
