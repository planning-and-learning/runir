// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SYNTAX_CNF_GRAMMAR_DECLARATIONS_HPP_
#define RUNIR_KR_DL_SYNTAX_CNF_GRAMMAR_DECLARATIONS_HPP_

#include "runir/kr/dl/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <memory>
#include <type_traits>
#include <urd/elements/concepts.hpp>
#include <urd/elements/flat_containers_decl.hpp>
#include <urd/elements/out_of_line.hpp>
#include <variant>

namespace runir::kr::dl::cnf_grammar
{

struct Grammar
{
    using storage = urd::interned;
    static constexpr auto name = "Grammar";
};

template<runir::kr::dl::CategoryTag Category>
struct NonTerminal
{
    static constexpr std::string_view name = urd::joined_name<"NonTerminal", Category::name>;
    using storage = urd::interned;
};

template<runir::kr::dl::CategoryTag Category>
struct DerivationRule
{
    static constexpr std::string_view name = urd::joined_name<"DerivationRule", Category::name>;
    using storage = urd::interned;
};

template<runir::kr::dl::CategoryTag Category>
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

    template<runir::kr::dl::CategoryTag Category>
    using Tags = runir::kr::dl::BaseConstructorTags<Category>;

    template<runir::kr::dl::CategoryTag Category>
    using Operand = urd::index<NonTerminal<Category>>;

    using Argument = urd::flat_variant<Operand<runir::kr::dl::ConceptTag>, Operand<runir::kr::dl::RoleTag>>;
    using Vertex = Operand<runir::kr::dl::ConceptTag>;
    using Edge = Operand<runir::kr::dl::RoleTag>;
};

/// A constructor: one of Category's records. Stored as it is, not interned.
template<runir::kr::dl::CategoryTag Category>
using Constructor = urd::index_variant<runir::kr::dl::RecordTypes<CnfGrammarFamily, Category>>;

using ConceptTypes = runir::kr::dl::RecordTypes<CnfGrammarFamily, runir::kr::dl::ConceptTag>;

using RoleTypes = runir::kr::dl::RecordTypes<CnfGrammarFamily, runir::kr::dl::RoleTag>;

using BooleanTypes = runir::kr::dl::RecordTypes<CnfGrammarFamily, runir::kr::dl::BooleanTag>;

using NumericalTypes = runir::kr::dl::RecordTypes<CnfGrammarFamily, runir::kr::dl::NumericalTag>;

using NonTerminalTypes = boost::mp11::mp_transform<NonTerminal, runir::kr::dl::CategoryTags>;

using DerivationRuleTypes = boost::mp11::mp_transform<DerivationRule, runir::kr::dl::CategoryTags>;

using SubstitutionRuleTypes = boost::mp11::mp_transform<SubstitutionRule, runir::kr::dl::CategoryTags>;

using GrammarTypes = boost::mp11::mp_list<Grammar>;

using ConstructorRepositoryTypes =
    boost::mp11::mp_append<ConceptTypes, RoleTypes, BooleanTypes, NumericalTypes, NonTerminalTypes, DerivationRuleTypes, SubstitutionRuleTypes, GrammarTypes>;

/// The constructor repository of ConstructorRepositoryTypes (cnf_grammar/constructor_repository.hpp), a class of its own.
class ConstructorRepository;

using ConstructorRepositoryPtr = std::shared_ptr<ConstructorRepository>;

template<runir::kr::dl::ConstructorOf<CnfGrammarFamily, runir::kr::dl::ConceptTag> Tag>
using ConceptView = urd::index_view<runir::kr::dl::Concept<CnfGrammarFamily, Tag>, ConstructorRepository>;

template<runir::kr::dl::ConstructorOf<CnfGrammarFamily, runir::kr::dl::RoleTag> Tag>
using RoleView = urd::index_view<runir::kr::dl::Role<CnfGrammarFamily, Tag>, ConstructorRepository>;

template<runir::kr::dl::ConstructorOf<CnfGrammarFamily, runir::kr::dl::BooleanTag> Tag>
using BooleanView = urd::index_view<runir::kr::dl::Boolean<CnfGrammarFamily, Tag>, ConstructorRepository>;

template<runir::kr::dl::ConstructorOf<CnfGrammarFamily, runir::kr::dl::NumericalTag> Tag>
using NumericalView = urd::index_view<runir::kr::dl::Numerical<CnfGrammarFamily, Tag>, ConstructorRepository>;

template<typename T>
using EntityView = urd::index_view<T, ConstructorRepository>;

/// A constructor read through the repository: the view of the record it holds.
template<runir::kr::dl::CategoryTag Category>
using ConstructorView = boost::mp11::mp_apply<std::variant, boost::mp11::mp_transform<EntityView, runir::kr::dl::RecordTypes<CnfGrammarFamily, Category>>>;

template<runir::kr::dl::CategoryTag Category>
using NonTerminalView = urd::index_view<NonTerminal<Category>, ConstructorRepository>;

template<runir::kr::dl::CategoryTag Category>
using DerivationRuleView = urd::index_view<DerivationRule<Category>, ConstructorRepository>;

template<runir::kr::dl::CategoryTag Category>
using SubstitutionRuleView = urd::index_view<SubstitutionRule<Category>, ConstructorRepository>;

using GrammarView = urd::index_view<Grammar, ConstructorRepository>;
}

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/dl/syntax/cnf_grammar/formatter.cpp: a source writing or comparing a record calls them instead of compiling them for every record
/// below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::dl::cnf_grammar::ConstructorRepository>
{
    using kinds = runir::kr::dl::cnf_grammar::ConstructorRepositoryTypes;
};

#endif
