// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_REPOSITORY_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_REPOSITORY_HPP_

#include "runir/kr/arithmetic/outputs/syntax/feature_builder.hpp"
#include "runir/kr/arithmetic/outputs/syntax/feature_data.hpp"
#include "runir/kr/arithmetic/outputs/syntax/feature_view.hpp"
#include "runir/kr/arithmetic/syntax/repository.hpp"
#include "runir/kr/datalog/outputs/syntax/feature_builder.hpp"
#include "runir/kr/datalog/outputs/syntax/feature_data.hpp"
#include "runir/kr/datalog/outputs/syntax/feature_view.hpp"
#include "runir/kr/datalog/syntax/repository.hpp"
#include "runir/kr/atoms/outputs/syntax/feature_builder.hpp"
#include "runir/kr/atoms/outputs/syntax/feature_data.hpp"
#include "runir/kr/atoms/outputs/syntax/feature_view.hpp"
#include "runir/kr/atoms/syntax/repository.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_builder.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_data.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_view.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/features/syntax/feature_builder.hpp"
#include "runir/kr/features/syntax/feature_data.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/indexicals/outputs/syntax/feature_builder.hpp"
#include "runir/kr/indexicals/outputs/syntax/feature_data.hpp"
#include "runir/kr/indexicals/outputs/syntax/feature_view.hpp"
#include "runir/kr/indexicals/syntax/repository.hpp"
#include "runir/kr/measures/outputs/syntax/feature_builder.hpp"
#include "runir/kr/measures/outputs/syntax/feature_data.hpp"
#include "runir/kr/measures/outputs/syntax/feature_view.hpp"
#include "runir/kr/measures/syntax/repository.hpp"
#include "runir/kr/propositional/outputs/syntax/feature_builder.hpp"
#include "runir/kr/propositional/outputs/syntax/feature_data.hpp"
#include "runir/kr/propositional/outputs/syntax/feature_view.hpp"
#include "runir/kr/propositional/syntax/repository.hpp"
#include "runir/kr/relational/outputs/syntax/feature_builder.hpp"
#include "runir/kr/relational/outputs/syntax/feature_data.hpp"
#include "runir/kr/relational/outputs/syntax/feature_view.hpp"
#include "runir/kr/relational/expression/syntax/repository.hpp"

#include <boost/mp11.hpp>
#include <cstddef>
#include <memory>
#include <yggdrasil/formalism/builder.hpp>
#include <yggdrasil/formalism/interning.hpp>
#include <yggdrasil/formalism/layer.hpp>
#include <yggdrasil/formalism/nested.hpp>
#include <yggdrasil/formalism/symbol_context.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

namespace runir::kr::features
{

/// The language repositories nested in the features repository: those holding the expressions its concrete features
/// are (interned into). Those with inputs keep a pointer back to it (features()): an input names a Feature<C> by index.
using NestedLanguageRepositories = ygg::formalism::Nested<runir::kr::atoms::Repository,
                                                          runir::kr::description_logic::Repository,
                                                          runir::kr::relational::expression::Repository,
                                                          runir::kr::datalog::Repository,
                                                          runir::kr::indexicals::Repository,
                                                          runir::kr::measures::Repository,
                                                          runir::kr::arithmetic::Repository,
                                                          runir::kr::propositional::Repository>;

/// The features (Feature<C>, every language's concrete features, the records they refer to), over the language
/// repositories (nested, its own; those with inputs keep a pointer back to it). Numbered by ygg::next_layer(), the
/// process-wide counter, so that no two contexts share a number.
class Repository final :
    public ygg::formalism::SymbolContext<Repository, RepositoryTypes>,
    public ygg::formalism::Nests<Repository, NestedLanguageRepositories>
{
    using Base = ygg::formalism::SymbolContext<Repository, RepositoryTypes>;
    using NestsBase = ygg::formalism::Nests<Repository, NestedLanguageRepositories>;

    std::size_t m_index;

public:
    /// The types of the records it holds.
    using RepositoryTypes = runir::kr::features::RepositoryTypes;

    /// Over the planning repository the languages' records refer to; each language repository its own, built over it.
    explicit Repository(std::shared_ptr<const tyr::formalism::Repository> planning_repository) :
        Base(),
        NestsBase(std::make_shared<runir::kr::atoms::Repository>(planning_repository),
                  std::make_shared<runir::kr::description_logic::Repository>(planning_repository, *this),
                  std::make_shared<runir::kr::relational::expression::Repository>(planning_repository, *this),
                  std::make_shared<runir::kr::datalog::Repository>(*this),
                  std::make_shared<runir::kr::indexicals::Repository>(),
                  std::make_shared<runir::kr::measures::Repository>(*this),
                  std::make_shared<runir::kr::arithmetic::Repository>(*this),
                  std::make_shared<runir::kr::propositional::Repository>(planning_repository, *this)),
        m_index(ygg::next_layer())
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

}  // namespace runir::kr::features

// Its symbols' reads, finds and inserts instantiated once, where the library instantiates the repository (brokkr's
// include rule I7): a file that reads records through it completes none of its stores.
YGG_FORMALISM_SYMBOL_CONTEXT(extern, runir::kr::features::Repository, 16)

#endif
