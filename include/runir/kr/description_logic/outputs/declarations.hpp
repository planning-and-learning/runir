// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_DECLARATIONS_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_DECLARATIONS_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/features/declarations.hpp"

#include <boost/mp11.hpp>
#include <string_view>
#include <urd/elements/concepts.hpp>
#include <urd/elements/index.hpp>

namespace runir::kr::description_logic::outputs
{

/// The categories DL features have: relations (a concept or a role).
using Categories = boost::mp11::mp_list<runir::kr::features::RelationTag>;

/// Whether Category is one its features produce.
template<typename Category>
concept OutputCategory = boost::mp11::mp_contains<Categories, Category>::value;

/// A description-logic feature of Category (Relation): a concept or a role.
template<OutputCategory Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"DescriptionLogicFeature", Category::name>;
    using storage = urd::interned;
};

/// The records its features refer to besides its constructors (none).
using RecordTypes = boost::mp11::mp_list<>;


template<OutputCategory Category>
using ConcreteFeatureView = urd::index_view<ConcreteFeature<Category>, runir::kr::description_logic::Repository>;
}  // namespace runir::kr::description_logic::outputs

namespace runir::kr::description_logic
{
/// The kinds of its repository: its syntax, then its concrete features (one per category it produces), then its other
/// output records.
using RepositoryTypes = boost::mp11::mp_append<SyntaxTypes,
                                               boost::mp11::mp_transform<runir::kr::description_logic::outputs::ConcreteFeature, runir::kr::description_logic::outputs::Categories>,
                                               runir::kr::description_logic::outputs::RecordTypes>;
}  // namespace runir::kr::description_logic

/// The constructor repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/description_logic/syntax/formatter.cpp: a source writing or comparing a record calls them instead of compiling them for every record
/// below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::description_logic::Repository>
{
    using kinds = runir::kr::description_logic::RepositoryTypes;
};

#endif
