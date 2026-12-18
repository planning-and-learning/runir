// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ATOMS_OUTPUTS_DECLARATIONS_HPP_
#define RUNIR_KR_ATOMS_OUTPUTS_DECLARATIONS_HPP_

#include "runir/kr/atoms/declarations.hpp"
#include "runir/kr/features/declarations.hpp"

#include <boost/mp11.hpp>
#include <string_view>
#include <urd/elements/concepts.hpp>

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

}  // namespace runir::kr::atoms::outputs

#endif
