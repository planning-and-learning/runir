// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_DECLARATIONS_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_DECLARATIONS_HPP_

#include "runir/kr/description_logic/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <memory>
#include <type_traits>
#include <urd/elements/concepts.hpp>
#include <urd/elements/flat_containers_decl.hpp>
#include <urd/elements/out_of_line.hpp>
#include <variant>

namespace runir::kr::description_logic::grammar
{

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

struct GrammarTag
{
    using storage = urd::interned;
    static constexpr auto name = "Grammar";
};

struct GrammarFamily;

/// Grammar constructors: the base constructor tags, operands stored as grammar symbols (a non-terminal or a constructor).
/// The records name the family's tags, so the symbol type is spelled here, after Tags, rather than before the family.
struct GrammarFamily
{
    static constexpr auto name = "Grammar";

    template<runir::kr::description_logic::CategoryTag Category>
    using Tags = runir::kr::description_logic::BaseConstructorTags<Category>;

    template<runir::kr::description_logic::CategoryTag Category>
    using Operand = urd::flat_variant<urd::index<NonTerminal<Category>>, urd::index_variant<runir::kr::description_logic::RecordTypes<GrammarFamily, Category>>>;
};

/// A constructor: one of Category's records. Stored as it is, not interned.
template<runir::kr::description_logic::CategoryTag Category>
using Constructor = urd::index_variant<runir::kr::description_logic::RecordTypes<GrammarFamily, Category>>;

/// A grammar symbol of Category: a non-terminal or a constructor. Stored as it is, not interned.
template<runir::kr::description_logic::CategoryTag Category>
using ConstructorOrNonTerminal = GrammarFamily::Operand<Category>;

using ConceptTypes = runir::kr::description_logic::RecordTypes<GrammarFamily, runir::kr::description_logic::ConceptTag>;

using RoleTypes = runir::kr::description_logic::RecordTypes<GrammarFamily, runir::kr::description_logic::RoleTag>;

using NonTerminalTypes = boost::mp11::mp_transform<NonTerminal, runir::kr::description_logic::GrammarCategoryTags>;

using DerivationRuleTypes = boost::mp11::mp_transform<DerivationRule, runir::kr::description_logic::GrammarCategoryTags>;

using GrammarTypes = boost::mp11::mp_list<GrammarTag>;

using RepositoryTypes =
    boost::mp11::mp_append<ConceptTypes, RoleTypes, NonTerminalTypes, DerivationRuleTypes, GrammarTypes>;

/// The constructor repository of RepositoryTypes (grammar/constructor_repository.hpp), a class of its own.
class Repository;

using RepositoryPtr = std::shared_ptr<Repository>;

template<runir::kr::description_logic::ConstructorOf<GrammarFamily, runir::kr::description_logic::ConceptTag> Tag>
using ConceptView = urd::index_view<runir::kr::description_logic::Concept<GrammarFamily, Tag>, Repository>;

template<runir::kr::description_logic::ConstructorOf<GrammarFamily, runir::kr::description_logic::RoleTag> Tag>
using RoleView = urd::index_view<runir::kr::description_logic::Role<GrammarFamily, Tag>, Repository>;

template<typename T>
using EntityView = urd::index_view<T, Repository>;

/// A constructor read through the repository: the view of the record it holds.
template<runir::kr::description_logic::CategoryTag Category>
using ConstructorView = boost::mp11::mp_apply<std::variant, boost::mp11::mp_transform<EntityView, runir::kr::description_logic::RecordTypes<GrammarFamily, Category>>>;

template<runir::kr::description_logic::CategoryTag Category>
using NonTerminalView = urd::index_view<NonTerminal<Category>, Repository>;

/// A grammar symbol read through the repository: its non-terminal's or its constructor's view.
template<runir::kr::description_logic::CategoryTag Category>
using ConstructorOrNonTerminalView = std::variant<NonTerminalView<Category>, ConstructorView<Category>>;

template<runir::kr::description_logic::CategoryTag Category>
using DerivationRuleView = urd::index_view<DerivationRule<Category>, Repository>;

using GrammarView = urd::index_view<GrammarTag, Repository>;

}  // namespace runir::kr::description_logic::grammar

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/description_logic/syntax/grammar/formatter.cpp: a source writing or comparing a record calls them instead of compiling them for every record
/// below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::description_logic::grammar::Repository>
{
    using kinds = runir::kr::description_logic::grammar::RepositoryTypes;
};

#endif
