// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_DECLARATIONS_HPP_
#define RUNIR_KR_INDEXICALS_DECLARATIONS_HPP_

#include "runir/kr/features/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <memory>
#include <string_view>
#include <urd/elements/concepts.hpp>

namespace runir::kr::indexicals
{

/// A call argument of a module: its name and position (features::ArgumentIdentifier), which the call arguments are
/// indexed by; a relation argument also has its arity.
template<runir::kr::features::FeatureTag Category>
struct Argument
{
    static constexpr std::string_view name = urd::joined_name<"Argument", Category::name>;
    using storage = urd::interned;
};

/// A register of a module: its name, arity and position (features::RegisterIdentifier), which the register values are
/// indexed by. It holds one tuple of its arity, or none.
struct Register
{
    static constexpr std::string_view name = "Register";
    using storage = urd::interned;
};

/**
 * The surface syntax of registers and call arguments: (:register r) and (:argument x), x of any category.
 */

struct RegisterSyntaxTag
{
    static constexpr auto keyword = ":register";
};

struct ArgumentSyntaxTag
{
    static constexpr auto keyword = ":argument";
};

/// The registers and call arguments of every category: the kinds of its repository.
using RepositoryTypes = boost::mp11::mp_list<Register,
                                             Argument<runir::kr::features::RelationTag>,
                                             Argument<runir::kr::features::BooleanTag>,
                                             Argument<runir::kr::features::NumericalTag>>;

/// What an indexical feature of Category refers to: a register (relations) or a call argument.
template<runir::kr::features::FeatureTag Category>
struct ReferenceTypesOf
{
    using type = boost::mp11::mp_list<Argument<Category>>;
};

template<>
struct ReferenceTypesOf<runir::kr::features::RelationTag>
{
    using type = boost::mp11::mp_list<Register, Argument<runir::kr::features::RelationTag>>;
};

template<runir::kr::features::FeatureTag Category>
using ReferenceTypes = typename ReferenceTypesOf<Category>::type;

/// The feature category of a register or an argument.
template<typename T>
struct category_of;

template<runir::kr::features::FeatureTag Category>
struct category_of<Argument<Category>>
{
    using type = Category;
};

template<>
struct category_of<Register>
{
    using type = runir::kr::features::RelationTag;
};

template<typename T>
using category_of_t = typename category_of<T>::type;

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
