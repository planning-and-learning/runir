// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_DECLARATIONS_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_DECLARATIONS_HPP_

#include "runir/kr/description_logic/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <memory>
#include <type_traits>
#include <urd/elements/concepts.hpp>
#include <urd/elements/flat_containers_decl.hpp>
#include <urd/elements/out_of_line.hpp>
#include <variant>

namespace runir::kr::description_logic::cnf_grammar
{

struct Grammar
{
    using storage = urd::interned;
    static constexpr auto name = "Grammar";
};

template<runir::kr::description_logic::CategoryTag Category>
struct NonTerminal
{
    static constexpr std::string_view name = urd::joined_name<"NonTerminal", Category::name>;
    using storage = urd::interned;
};

template<runir::kr::description_logic::CategoryTag Category>
struct DerivationRule
{
    static constexpr std::string_view name = urd::joined_name<"DerivationRule", Category::name>;
    using storage = urd::interned;
};

template<runir::kr::description_logic::CategoryTag Category>
struct SubstitutionRule
{
    static constexpr std::string_view name = urd::joined_name<"SubstitutionRule", Category::name>;
    using storage = urd::interned;
};

struct CnfGrammarFamily;

/// CNF grammar constructors: the base constructor tags, operands non-terminals.
struct CnfGrammarFamily
{
    static constexpr auto name = "CnfGrammar";

    template<runir::kr::description_logic::CategoryTag Category>
    using Tags = runir::kr::description_logic::BaseConstructorTags<Category>;

    template<runir::kr::description_logic::CategoryTag Category>
    using Operand = urd::index<NonTerminal<Category>>;
};

/// A constructor: one of Category's records. Stored as it is, not interned.
template<runir::kr::description_logic::CategoryTag Category>
using Constructor = urd::index_variant<runir::kr::description_logic::RecordTypes<CnfGrammarFamily, Category>>;

using ConceptTypes = runir::kr::description_logic::RecordTypes<CnfGrammarFamily, runir::kr::description_logic::ConceptTag>;

using RoleTypes = runir::kr::description_logic::RecordTypes<CnfGrammarFamily, runir::kr::description_logic::RoleTag>;

using NonTerminalTypes = boost::mp11::mp_transform<NonTerminal, runir::kr::description_logic::GrammarCategoryTags>;

using DerivationRuleTypes = boost::mp11::mp_transform<DerivationRule, runir::kr::description_logic::GrammarCategoryTags>;

using SubstitutionRuleTypes = boost::mp11::mp_transform<SubstitutionRule, runir::kr::description_logic::GrammarCategoryTags>;

using GrammarTypes = boost::mp11::mp_list<Grammar>;

using RepositoryTypes =
    boost::mp11::mp_append<ConceptTypes, RoleTypes, NonTerminalTypes, DerivationRuleTypes, SubstitutionRuleTypes, GrammarTypes>;

/// The constructor repository of RepositoryTypes (cnf_grammar/constructor_repository.hpp), a class of its own.
class Repository;

using RepositoryPtr = std::shared_ptr<Repository>;

template<runir::kr::description_logic::ConstructorOf<CnfGrammarFamily, runir::kr::description_logic::ConceptTag> Tag>
using ConceptView = urd::index_view<runir::kr::description_logic::Concept<CnfGrammarFamily, Tag>, Repository>;

template<runir::kr::description_logic::ConstructorOf<CnfGrammarFamily, runir::kr::description_logic::RoleTag> Tag>
using RoleView = urd::index_view<runir::kr::description_logic::Role<CnfGrammarFamily, Tag>, Repository>;

template<typename T>
using EntityView = urd::index_view<T, Repository>;

/// A constructor read through the repository: the view of the record it holds.
template<runir::kr::description_logic::CategoryTag Category>
using ConstructorView = boost::mp11::mp_apply<std::variant, boost::mp11::mp_transform<EntityView, runir::kr::description_logic::RecordTypes<CnfGrammarFamily, Category>>>;

template<runir::kr::description_logic::CategoryTag Category>
using NonTerminalView = urd::index_view<NonTerminal<Category>, Repository>;

template<runir::kr::description_logic::CategoryTag Category>
using DerivationRuleView = urd::index_view<DerivationRule<Category>, Repository>;

template<runir::kr::description_logic::CategoryTag Category>
using SubstitutionRuleView = urd::index_view<SubstitutionRule<Category>, Repository>;

using GrammarView = urd::index_view<Grammar, Repository>;
}

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/description_logic/syntax/cnf_grammar/formatter.cpp: a source writing or comparing a record calls them instead of compiling them for every record
/// below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::description_logic::cnf_grammar::Repository>
{
    using kinds = runir::kr::description_logic::cnf_grammar::RepositoryTypes;
};

#endif
