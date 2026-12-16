// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_REPOSITORY_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_REPOSITORY_HPP_

#include "runir/kr/description_logic/syntax/cnf_grammar/canonicalization.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/declarations.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/derivation_rule_builder.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/derivation_rule_data.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/derivation_rule_view.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/grammar_builder.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/grammar_data.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/grammar_view.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/non_terminal_builder.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/non_terminal_data.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/non_terminal_view.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/substitution_rule_builder.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/substitution_rule_data.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/substitution_rule_view.hpp"
#include "runir/kr/description_logic/syntax/concept_builder.hpp"
#include "runir/kr/description_logic/syntax/constructor_builder.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/syntax/role_data.hpp"
#include "runir/kr/description_logic/syntax/record_view.hpp"
#include "runir/kr/description_logic/syntax/input_builder.hpp"
#include "runir/kr/description_logic/syntax/role_builder.hpp"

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

namespace runir::kr::description_logic::cnf_grammar
{

/// The CNF grammar's records and their constructors, over the planning repository whose symbols their records refer to (nested, read only). Numbered by
/// ygg::next_layer(), the process-wide counter, so that no two contexts share a number.
class Repository final :
    public ygg::formalism::SymbolContext<Repository, RepositoryTypes>,
    public ygg::formalism::Nests<Repository, ygg::formalism::Nested<const tyr::formalism::Repository>>
{
    using Base = ygg::formalism::SymbolContext<Repository, RepositoryTypes>;
    using NestsBase = ygg::formalism::Nests<Repository, ygg::formalism::Nested<const tyr::formalism::Repository>>;

    std::size_t m_index;

public:
    explicit Repository(std::shared_ptr<const tyr::formalism::Repository> planning_repository) :
        Base(),
        NestsBase(std::move(planning_repository)),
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

}

// Its symbols' reads, finds and inserts instantiated once, where the library instantiates the repository (brokkr's
// include rule I7): a file that reads records through it completes none of its stores.
YGG_FORMALISM_SYMBOL_CONTEXT(extern, runir::kr::description_logic::cnf_grammar::Repository, 47)

#endif
