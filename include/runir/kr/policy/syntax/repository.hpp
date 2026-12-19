// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_REPOSITORY_HPP_
#define RUNIR_KR_POLICY_SYNTAX_REPOSITORY_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/features/syntax/repository.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/syntax/canonicalization.hpp"
#include "runir/kr/policy/syntax/condition_builder.hpp"
#include "runir/kr/policy/syntax/condition_view.hpp"
#include "runir/kr/policy/syntax/effect_builder.hpp"
#include "runir/kr/policy/syntax/effect_view.hpp"
#include "runir/kr/policy/syntax/memory_state_builder.hpp"
#include "runir/kr/policy/syntax/memory_state_data.hpp"
#include "runir/kr/policy/syntax/memory_state_view.hpp"
#include "runir/kr/policy/syntax/module_builder.hpp"
#include "runir/kr/policy/syntax/module_data.hpp"
#include "runir/kr/policy/syntax/module_symbol_builder.hpp"
#include "runir/kr/policy/syntax/module_symbol_data.hpp"
#include "runir/kr/policy/syntax/module_symbol_view.hpp"
#include "runir/kr/policy/syntax/module_view.hpp"
#include "runir/kr/policy/syntax/order_term_builder.hpp"
#include "runir/kr/policy/syntax/program_builder.hpp"
#include "runir/kr/policy/syntax/program_data.hpp"
#include "runir/kr/policy/syntax/program_view.hpp"
#include "runir/kr/policy/syntax/rule_builder.hpp"
#include "runir/kr/policy/syntax/rule_data.hpp"
#include "runir/kr/policy/syntax/rule_variant_builder.hpp"
#include "runir/kr/policy/syntax/rule_variant_data.hpp"
#include "runir/kr/policy/syntax/rule_variant_view.hpp"
#include "runir/kr/policy/syntax/rule_view.hpp"

#include <boost/mp11.hpp>
#include <cassert>
#include <memory>
#include <urd/config.hpp>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <yggdrasil/formalism/builder.hpp>
#include <yggdrasil/formalism/interning.hpp>
#include <yggdrasil/formalism/layer.hpp>
#include <yggdrasil/formalism/nested.hpp>
#include <yggdrasil/formalism/symbol_context.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

namespace runir::kr::policy
{

/// The policy language's records, over the features repository (nested), which holds the features they observe. Numbered by ygg::next_layer(), the process-wide
/// counter, so that no two contexts share a number.
class Repository final :
    public ygg::formalism::SymbolContext<Repository, RepositoryTypes>,
    public ygg::formalism::Nests<Repository, ygg::formalism::Nested<runir::kr::features::Repository>>
{
public:
    /// The types of the records it holds.
    using RepositoryTypes = runir::kr::policy::RepositoryTypes;

private:
    using Base = ygg::formalism::SymbolContext<Repository, RepositoryTypes>;
    using NestsBase = ygg::formalism::Nests<Repository, ygg::formalism::Nested<runir::kr::features::Repository>>;

    std::size_t m_index;

public:
    /// Over a features repository, shared with the classifier repository whose classifiers judge its programs.
    explicit Repository(runir::kr::features::RepositoryPtr features) : Base(), NestsBase(std::move(features)), m_index(ygg::next_layer()) { this->clear(); }

    /// Over a features repository of its own, over the planning repository.
    explicit Repository(const std::shared_ptr<const tyr::formalism::Repository>& planning_repository) :
        Repository(std::make_shared<runir::kr::features::Repository>(planning_repository))
    {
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

}

// Its symbols' reads, finds and inserts instantiated once, where the library instantiates the repository (brokkr's
// include rule I7): a file that reads records through it completes none of its stores.
YGG_FORMALISM_SYMBOL_CONTEXT(extern, runir::kr::policy::Repository, 27)

#endif
