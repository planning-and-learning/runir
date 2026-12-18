// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_OUTPUTS_DECLARATIONS_HPP_
#define RUNIR_KR_INDEXICALS_OUTPUTS_DECLARATIONS_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/indexicals/declarations.hpp"

#include <boost/mp11.hpp>

#include <string_view>
#include <urd/elements/concepts.hpp>
#include <urd/elements/index.hpp>

namespace runir::kr::indexicals::outputs
{

/// An indexical feature of Category: a register or a call argument, whose value the execution state supplies.
/// The categories its features produce: registers and call arguments of every category.
using Categories = runir::kr::features::FeatureCategories;

/// Whether Category is one its features produce.
template<typename Category>
concept OutputCategory = boost::mp11::mp_contains<Categories, Category>::value;

template<OutputCategory Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"IndexicalFeature", Category::name>;
    using storage = urd::interned;
};

/// The registers and arguments an indexical feature of Category refers to.
template<runir::kr::features::FeatureTag Category>
using FeatureReferenceTypes = ReferenceTypes<Category>;

/// The records its features refer to besides the indexicals repository's (none).
using RecordTypes = boost::mp11::mp_list<>;


template<OutputCategory Category>
using ConcreteFeatureView = urd::index_view<ConcreteFeature<Category>, runir::kr::indexicals::Repository>;
}  // namespace runir::kr::indexicals::outputs

namespace runir::kr::indexicals
{
/// The kinds of its repository: its syntax, then its concrete features (one per category it produces), then its other
/// output records.
using RepositoryTypes = boost::mp11::mp_append<SyntaxTypes,
                                               boost::mp11::mp_transform<runir::kr::indexicals::outputs::ConcreteFeature, runir::kr::indexicals::outputs::Categories>,
                                               runir::kr::indexicals::outputs::RecordTypes>;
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
