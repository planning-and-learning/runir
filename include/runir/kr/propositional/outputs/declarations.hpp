// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_OUTPUTS_DECLARATIONS_HPP_
#define RUNIR_KR_PROPOSITIONAL_OUTPUTS_DECLARATIONS_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/propositional/declarations.hpp"

#include <boost/mp11.hpp>
#include <string_view>
#include <urd/elements/concepts.hpp>
#include <urd/elements/index.hpp>

namespace runir::kr::propositional::outputs
{

/// The categories a propositional feature has: Boolean.
using Categories = boost::mp11::mp_list<runir::kr::features::BooleanTag>;

template<typename Category>
concept OutputCategory = boost::mp11::mp_contains<Categories, Category>::value;

/// A propositional feature of Category: its expression, one of the propositional records (ExpressionTypes).
template<OutputCategory Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"PropositionalFeature", Category::name>;
    using storage = urd::interned;
};

/// The records propositional features refer to besides themselves, in the hub: none (their expressions are the
/// propositional repository's).
using RecordTypes = boost::mp11::mp_list<>;

template<OutputCategory Category>
using ConcreteFeatureView = urd::index_view<ConcreteFeature<Category>, runir::kr::propositional::Repository>;
}  // namespace runir::kr::propositional::outputs

namespace runir::kr::propositional
{
/// The kinds of its repository: its syntax, then its concrete features (one per category it produces), then its other
/// output records.
using RepositoryTypes = boost::mp11::mp_append<SyntaxTypes,
                                               boost::mp11::mp_transform<runir::kr::propositional::outputs::ConcreteFeature, runir::kr::propositional::outputs::Categories>,
                                               runir::kr::propositional::outputs::RecordTypes>;
}  // namespace runir::kr::propositional

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/propositional/syntax/repository.cpp: a source writing or comparing a record calls them instead of compiling them
/// for every record below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::propositional::Repository>
{
    using kinds = runir::kr::propositional::RepositoryTypes;
};

#endif
