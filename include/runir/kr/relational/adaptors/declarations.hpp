// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_ADAPTORS_DECLARATIONS_HPP_
#define RUNIR_KR_RELATIONAL_ADAPTORS_DECLARATIONS_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/relational/expression/declarations.hpp"

#include <boost/mp11.hpp>
#include <string_view>
#include <urd/elements/concepts.hpp>

namespace runir::kr::relational::adaptors
{

/// The categories a query produces: a relation (its rows, of its columns' arity), and a numerical (n_value: the least
/// value in its one column, infinity if it has no row).
using Categories = boost::mp11::mp_list<runir::kr::features::RelationTag, runir::kr::description_logic::NumericalTag>;

template<typename Category>
concept QueryCategory = boost::mp11::mp_contains<Categories, Category>::value;

/// A relational feature of Category: a query of the expression repository (expression/), whose inputs read other
/// features.
template<QueryCategory Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"RelationalFeature", Category::name>;
    using storage = urd::interned;
};

/// The records relational features refer to besides themselves: none (their queries are the expression repository's).
using RecordTypes = boost::mp11::mp_list<>;

/// The evaluation of relational features over states (features::ModuleEvaluation's for queries).
template<typename Kind, typename Mode>
class Evaluation;

}  // namespace runir::kr::relational::adaptors

#endif
