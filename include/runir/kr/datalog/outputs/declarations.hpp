// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_OUTPUTS_DECLARATIONS_HPP_
#define RUNIR_KR_DATALOG_OUTPUTS_DECLARATIONS_HPP_

#include "runir/kr/features/declarations.hpp"

#include <boost/mp11.hpp>
#include <string_view>
#include <urd/elements/concepts.hpp>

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
}  // namespace runir::kr::datalog::outputs

#endif
