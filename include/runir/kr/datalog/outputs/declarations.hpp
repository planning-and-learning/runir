// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_OUTPUTS_DECLARATIONS_HPP_
#define RUNIR_KR_DATALOG_OUTPUTS_DECLARATIONS_HPP_

#include "runir/kr/datalog/declarations.hpp"
#include "runir/kr/features/declarations.hpp"

#include <boost/mp11.hpp>
#include <string_view>
#include <urd/elements/concepts.hpp>
#include <urd/elements/index.hpp>

namespace runir::kr::datalog::outputs
{

/// A Datalog program of a module, as features read it: its rules (in the Repository), the relation feature bound
/// to each input slot, and the heads that features read (its outputs).
struct Program
{
    static constexpr std::string_view name = "BoundDatalogProgram";
    using storage = urd::interned;
};

/// A Datalog feature: a head of a program, its rows (of any arity).
using Categories = boost::mp11::mp_list<runir::kr::features::RelationTag>;

/// Whether Category is one its features produce.
template<typename Category>
concept OutputCategory = boost::mp11::mp_contains<Categories, Category>::value;

template<OutputCategory Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"DatalogFeature", Category::name>;
    using storage = urd::interned;
};

/// The records Datalog features refer to: their programs.
using RecordTypes = boost::mp11::mp_list<Program>;

template<OutputCategory Category>
using ConcreteFeatureView = urd::index_view<ConcreteFeature<Category>, runir::kr::datalog::Repository>;

using ProgramView = urd::index_view<Program, runir::kr::datalog::Repository>;
}  // namespace runir::kr::datalog::outputs

namespace runir::kr::datalog
{
/// The kinds of its repository: its syntax, then its concrete features (one per category it produces), then its other
/// output records.
using RepositoryTypes = boost::mp11::mp_append<SyntaxTypes,
                                               boost::mp11::mp_transform<runir::kr::datalog::outputs::ConcreteFeature, runir::kr::datalog::outputs::Categories>,
                                               runir::kr::datalog::outputs::RecordTypes>;
}  // namespace runir::kr::datalog

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/datalog/syntax/formatter.cpp: a source writing or comparing a record calls them instead of compiling them for every record
/// below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::datalog::Repository>
{
    using kinds = runir::kr::datalog::RepositoryTypes;
};

#endif
