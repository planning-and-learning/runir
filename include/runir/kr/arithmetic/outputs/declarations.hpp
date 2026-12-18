// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_OUTPUTS_DECLARATIONS_HPP_
#define RUNIR_KR_ARITHMETIC_OUTPUTS_DECLARATIONS_HPP_

#include "runir/kr/arithmetic/declarations.hpp"
#include "runir/kr/features/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <string_view>
#include <type_traits>
#include <urd/elements/concepts.hpp>
#include <urd/elements/index.hpp>

namespace runir::kr::arithmetic::outputs
{

/// The categories an arithmetic feature has: a comparison is Boolean, a constant or an operation numerical.
using Categories = boost::mp11::mp_list<runir::kr::features::BooleanTag, runir::kr::features::NumericalTag>;

template<typename Category>
concept OutputCategory = boost::mp11::mp_contains<Categories, Category>::value;

/// An arithmetic feature of Category: its expression, one of the arithmetic records of Category (ExpressionTypes).
template<OutputCategory Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"ArithmeticFeature", Category::name>;
    using storage = urd::interned;
};

/// The records an arithmetic feature of Category's expression is one of.
template<OutputCategory Category>
using ExpressionTypes = std::conditional_t<std::same_as<Category, runir::kr::features::BooleanTag>,
                                           runir::kr::arithmetic::BooleanExpressionTypes,
                                           runir::kr::arithmetic::NumericalExpressionTypes>;

/// The records arithmetic features refer to besides themselves, in the hub: none (their expressions are the arithmetic
/// repository's).
using RecordTypes = boost::mp11::mp_list<>;

template<OutputCategory Category>
using ConcreteFeatureView = urd::index_view<ConcreteFeature<Category>, runir::kr::arithmetic::Repository>;
}  // namespace runir::kr::arithmetic::outputs

namespace runir::kr::arithmetic
{
/// The kinds of its repository: its syntax, then its concrete features (one per category it produces), then its other
/// output records.
using RepositoryTypes = boost::mp11::mp_append<SyntaxTypes,
                                               boost::mp11::mp_transform<runir::kr::arithmetic::outputs::ConcreteFeature, runir::kr::arithmetic::outputs::Categories>,
                                               runir::kr::arithmetic::outputs::RecordTypes>;
}  // namespace runir::kr::arithmetic

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/arithmetic/syntax/repository.cpp: a source writing or comparing a record calls them instead of compiling them
/// for every record below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::arithmetic::Repository>
{
    using kinds = runir::kr::arithmetic::RepositoryTypes;
};

#endif
