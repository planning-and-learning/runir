// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SYNTAX_CNF_GRAMMAR_CONSTRUCTOR_REPOSITORY_HPP_
#define RUNIR_KR_DL_SYNTAX_CNF_GRAMMAR_CONSTRUCTOR_REPOSITORY_HPP_

#include "runir/kr/dl/syntax/argument_builder.hpp"
#include "runir/kr/dl/syntax/boolean_builder.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/canonicalization.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/declarations.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/derivation_rule_builder.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/derivation_rule_data.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/derivation_rule_view.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/grammar_builder.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/grammar_data.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/grammar_view.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/non_terminal_builder.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/non_terminal_data.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/non_terminal_view.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/substitution_rule_builder.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/substitution_rule_data.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/substitution_rule_view.hpp"
#include "runir/kr/dl/syntax/concept_builder.hpp"
#include "runir/kr/dl/syntax/constructor_builder.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/syntax/repository_detail.hpp"
#include "runir/kr/dl/syntax/numerical_builder.hpp"
#include "runir/kr/dl/syntax/numerical_data.hpp"
#include "runir/kr/dl/syntax/query_builder.hpp"
#include "runir/kr/dl/syntax/record_view.hpp"
#include "runir/kr/dl/syntax/register_builder.hpp"
#include "runir/kr/dl/syntax/role_builder.hpp"

#include <boost/mp11.hpp>
#include <memory>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <yggdrasil/formalism/builder.hpp>
#include <yggdrasil/formalism/interning.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

namespace runir::kr::dl::cnf_grammar
{

/// Its constructors, in a class of its own (named, so that names that mention it spell its name, not its types).
class ConstructorRepository final : public runir::kr::dl::detail::BasicConstructorRepository<ConstructorRepository, ConstructorRepositoryTypes>
{
public:
    explicit ConstructorRepository(std::shared_ptr<const tyr::formalism::Repository> planning_repository) :
        runir::kr::dl::detail::BasicConstructorRepository<ConstructorRepository, ConstructorRepositoryTypes>(std::move(planning_repository))
    {
    }
};

/// Its builder types under a name of their own (yggdrasil's NamesList).
struct Builders : boost::mp11::mp_apply<ygg::formalism::Builders, ConstructorRepositoryTypes>
{
};

using Builder = ygg::formalism::BasicBuilderStorage<ConstructorRepository, Builders>;

using ygg::formalism::checkout;

}

// Its symbols' reads, finds and inserts instantiated once, where the library instantiates the repository (brokkr's
// include rule I7): a file that reads records through it completes none of its stores.
YGG_FORMALISM_SYMBOL_CONTEXT(extern, runir::kr::dl::cnf_grammar::ConstructorRepository, 62)

#endif
