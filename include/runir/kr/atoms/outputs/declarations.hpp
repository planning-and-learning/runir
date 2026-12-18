// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ATOMS_OUTPUTS_DECLARATIONS_HPP_
#define RUNIR_KR_ATOMS_OUTPUTS_DECLARATIONS_HPP_

#include "runir/kr/atoms/declarations.hpp"
#include "runir/kr/features/declarations.hpp"

#include <boost/mp11.hpp>
#include <string_view>
#include <urd/elements/concepts.hpp>
#include <urd/elements/index.hpp>

namespace runir::kr::atoms::outputs
{

/// The category an atoms feature produces: a relation (the predicate's atoms, of its arity).
using Categories = boost::mp11::mp_list<runir::kr::features::RelationTag>;

template<typename Category>
concept OutputCategory = boost::mp11::mp_contains<Categories, Category>::value;

/// An atoms feature: the atoms of a predicate in the state or the goal.
template<OutputCategory Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"AtomsFeature", Category::name>;
    using storage = urd::interned;
};

/// The records an atoms feature may be.
template<OutputCategory Category>
using ExpressionTypes = AtomTypes;

/// The records atoms features refer to besides themselves, in the hub: none (their atoms are the atoms repository's).
using RecordTypes = boost::mp11::mp_list<>;


template<OutputCategory Category>
using ConcreteFeatureView = urd::index_view<ConcreteFeature<Category>, runir::kr::atoms::Repository>;
}  // namespace runir::kr::atoms::outputs

namespace runir::kr::atoms
{
/// The kinds of its repository: its syntax, then its concrete features (one per category it produces), then its other
/// output records.
using RepositoryTypes = boost::mp11::mp_append<SyntaxTypes,
                                               boost::mp11::mp_transform<runir::kr::atoms::outputs::ConcreteFeature, runir::kr::atoms::outputs::Categories>,
                                               runir::kr::atoms::outputs::RecordTypes>;
}  // namespace runir::kr::atoms

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/atoms/syntax/repository.cpp (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::atoms::Repository>
{
    using kinds = runir::kr::atoms::RepositoryTypes;
};

#endif
