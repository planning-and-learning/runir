// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_OUTPUTS_DECLARATIONS_HPP_
#define RUNIR_KR_RELATIONAL_OUTPUTS_DECLARATIONS_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/relational/expression/declarations.hpp"

#include <boost/mp11.hpp>
#include <string_view>
#include <urd/elements/concepts.hpp>
#include <urd/elements/index.hpp>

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

template<OutputCategory Category>
using ConcreteFeatureView = urd::index_view<ConcreteFeature<Category>, runir::kr::relational::expression::Repository>;
}  // namespace runir::kr::relational::outputs

namespace runir::kr::relational::expression
{
/// The kinds of its repository: its syntax, then its concrete features (one per category it produces), then its other
/// output records.
using RepositoryTypes = boost::mp11::mp_append<SyntaxTypes,
                                               boost::mp11::mp_transform<runir::kr::relational::outputs::ConcreteFeature, runir::kr::relational::outputs::Categories>,
                                               runir::kr::relational::outputs::RecordTypes>;
}  // namespace runir::kr::relational::expression

/// The expression repository's builders, of its kinds, are written (as are their views), compared and hashed out of
/// line, in src/kr/relational/expression/syntax/formatter.cpp (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::relational::expression::Repository>
{
    using kinds = runir::kr::relational::expression::RepositoryTypes;
};

#endif
