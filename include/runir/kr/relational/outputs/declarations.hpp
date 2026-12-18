// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_OUTPUTS_DECLARATIONS_HPP_
#define RUNIR_KR_RELATIONAL_OUTPUTS_DECLARATIONS_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/relational/expression/declarations.hpp"

#include <boost/mp11.hpp>
#include <string_view>
#include <urd/elements/concepts.hpp>

namespace runir::kr::relational::outputs
{

/// The category a query produces: a relation (its rows, of its columns' arity).
using Categories = boost::mp11::mp_list<runir::kr::features::RelationTag>;

template<typename Category>
concept OutputCategory = boost::mp11::mp_contains<Categories, Category>::value;

/// A relational feature of Category: a query of the expression repository (expression/), whose inputs read other
/// features.
template<OutputCategory Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"RelationalFeature", Category::name>;
    using storage = urd::interned;
};

/// The records relational features refer to besides themselves: none (their queries are the expression repository's).
using RecordTypes = boost::mp11::mp_list<>;
}  // namespace runir::kr::relational::outputs

#endif
