// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_REPOSITORY_HPP_
#define RUNIR_KR_POLICY_SYNTAX_REPOSITORY_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/policy/syntax/condition_builder.hpp"
#include "runir/kr/policy/syntax/condition_view.hpp"
#include "runir/kr/policy/syntax/effect_builder.hpp"
#include "runir/kr/policy/syntax/effect_view.hpp"
#include "runir/kr/features/dl/syntax/feature_builder.hpp"
#include "runir/kr/features/dl/syntax/feature_data.hpp"
#include "runir/kr/features/dl/syntax/feature_view.hpp"
#include "runir/kr/policy/syntax/canonicalization.hpp"
#include "runir/kr/policy/syntax/module_builder.hpp"
#include "runir/kr/policy/syntax/module_data.hpp"
#include "runir/kr/policy/syntax/module_view.hpp"
#include "runir/kr/policy/syntax/order_term_builder.hpp"
#include "runir/kr/policy/syntax/program_builder.hpp"
#include "runir/kr/policy/syntax/program_data.hpp"
#include "runir/kr/policy/syntax/program_view.hpp"
#include "runir/kr/policy/syntax/rule_builder.hpp"
#include "runir/kr/policy/syntax/rule_data.hpp"
#include "runir/kr/policy/syntax/rule_view.hpp"
#include "runir/kr/features/syntax/feature_builder.hpp"
#include "runir/kr/features/syntax/feature_data.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/policy/syntax/memory_state_builder.hpp"
#include "runir/kr/policy/syntax/memory_state_data.hpp"
#include "runir/kr/policy/syntax/memory_state_view.hpp"
#include "runir/kr/policy/syntax/module_symbol_builder.hpp"
#include "runir/kr/policy/syntax/module_symbol_data.hpp"
#include "runir/kr/policy/syntax/module_symbol_view.hpp"
#include "runir/kr/policy/syntax/rule_variant_builder.hpp"
#include "runir/kr/policy/syntax/rule_variant_data.hpp"
#include "runir/kr/policy/syntax/rule_variant_view.hpp"
#include "runir/kr/classifier/syntax/canonicalization.hpp"
#include "runir/kr/classifier/syntax/classifier_builder.hpp"
#include "runir/kr/classifier/syntax/classifier_data.hpp"
#include "runir/kr/classifier/syntax/classifier_view.hpp"

#include <utility>
#include <yggdrasil/formalism/builder.hpp>
#include <yggdrasil/formalism/interning.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>
#include "runir/kr/dl/syntax/repository.hpp"
#include "runir/kr/policy/declarations.hpp"
#include <boost/mp11.hpp>
#include <cassert>
#include <memory>
#include <urd/config.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/layer.hpp>
#include <yggdrasil/formalism/nested.hpp>
#include <yggdrasil/formalism/symbol_context.hpp>

namespace runir::kr::policy
{

/// Policy records, over the DL repository whose records its rules refer to (nested, interned into). Derived is the
/// repository class (Repository, below): the context of its records' views and builders, so that their
/// names spell its name instead of every one of its types.
template<typename Derived, typename Types>
class BasicRepository :
    public ygg::formalism::SymbolContext<Derived, Types>,
    public ygg::formalism::Nests<Derived, ygg::formalism::Nested<runir::kr::dl::ConstructorRepository>>
{
    using Base = ygg::formalism::SymbolContext<Derived, Types>;
    using NestsBase = ygg::formalism::Nests<Derived, ygg::formalism::Nested<runir::kr::dl::ConstructorRepository>>;

public:
    /// The types of the records it holds.
    using RepositoryTypes = Types;
    using DlRepositoryPtr = runir::kr::dl::ConstructorRepositoryPtr;

private:
    size_t m_index;

    /// Constructed only as its Derived, which forwards to it (a CRTP base, not a class of its own).
    friend Derived;

    /// Over the DL repository whose records its rules refer to. Numbered by ygg::next_layer(), the process-wide counter,
    /// so that no two contexts share a number.
    explicit BasicRepository(DlRepositoryPtr dl_repository) : Base(), NestsBase(std::move(dl_repository)), m_index(ygg::next_layer()) { this->clear(); }

public:
    BasicRepository(const BasicRepository&) = delete;
    BasicRepository& operator=(const BasicRepository&) = delete;
    BasicRepository(BasicRepository&&) = delete;
    BasicRepository& operator=(BasicRepository&&) = delete;
    ~BasicRepository() = default;

    /// The repository's number, as urd's views ask of a context.
    [[nodiscard]] std::size_t layer() const noexcept { return m_index; }

    using Base::find;
    using Base::insert;
    using Base::view;
    using NestsBase::get;
    using NestsBase::pointer;
};


/// The policy language's records, the classifiers among them, in a class of its own (named, so that names that mention it
/// spell its name, not its types).
class Repository final : public runir::kr::policy::BasicRepository<Repository, RepositoryTypes>
{
public:
    explicit Repository(DlRepositoryPtr dl_repository) :
        runir::kr::policy::BasicRepository<Repository, RepositoryTypes>(std::move(dl_repository))
    {
    }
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
YGG_FORMALISM_SYMBOL_CONTEXT(extern, runir::kr::policy::Repository, 42)

#endif
