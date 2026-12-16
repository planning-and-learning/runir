// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_DECLARATIONS_HPP_
#define RUNIR_KR_INDEXICALS_DECLARATIONS_HPP_

#include "runir/kr/description_logic/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <memory>
#include <string_view>
#include <urd/elements/concepts.hpp>

namespace runir::kr::indexicals
{

/// A call argument of a module: its name and position (description_logic::ArgumentIdentifier), which the call arguments are indexed by.
template<runir::kr::description_logic::ValueCategoryTag Category>
struct Argument
{
    static constexpr std::string_view name = urd::joined_name<"Argument", Category::name>;
    using storage = urd::interned;
};

/// A register of a module: its name and position (description_logic::RegisterIdentifier), which the register values are indexed by.
template<runir::kr::description_logic::ConceptOrRoleTag Category>
struct Register
{
    static constexpr std::string_view name = urd::joined_name<"Register", Category::name>;
    using storage = urd::interned;
};

/// The registers and call arguments of every category: the kinds of its repository.
using RepositoryTypes = boost::mp11::mp_list<Register<runir::kr::description_logic::ConceptTag>,
                                         Register<runir::kr::description_logic::RoleTag>,
                                         Argument<runir::kr::description_logic::ConceptTag>,
                                         Argument<runir::kr::description_logic::RoleTag>,
                                         Argument<runir::kr::description_logic::BooleanTag>,
                                         Argument<runir::kr::description_logic::NumericalTag>>;

/// What an indexical feature of Category refers to: a register (concepts and roles) or a call argument.
template<runir::kr::description_logic::ValueCategoryTag Category>
struct ReferenceTypesOf
{
    using type = boost::mp11::mp_list<Argument<Category>>;
};

template<runir::kr::description_logic::ConceptOrRoleTag Category>
struct ReferenceTypesOf<Category>
{
    using type = boost::mp11::mp_list<Register<Category>, Argument<Category>>;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
using ReferenceTypes = typename ReferenceTypesOf<Category>::type;

/// The DL category of a register or an argument.
template<typename T>
struct category_of;

template<runir::kr::description_logic::ValueCategoryTag Category>
struct category_of<Argument<Category>>
{
    using type = Category;
};

template<runir::kr::description_logic::ConceptOrRoleTag Category>
struct category_of<Register<Category>>
{
    using type = Category;
};

template<typename T>
using category_of_t = typename category_of<T>::type;

/// Whether a record is a register (of either category).
template<typename T>
inline constexpr bool is_register = false;

template<runir::kr::description_logic::ConceptOrRoleTag Category>
inline constexpr bool is_register<Register<Category>> = true;

/// The repository of RepositoryTypes (indexicals/syntax/repository.hpp), a class of its own.
class Repository;

using RepositoryPtr = std::shared_ptr<Repository>;

}  // namespace runir::kr::indexicals

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/indexicals/syntax/repository.cpp: a source writing or comparing a record calls them instead of compiling them for
/// every record below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::indexicals::Repository>
{
    using kinds = runir::kr::indexicals::RepositoryTypes;
};

#endif
