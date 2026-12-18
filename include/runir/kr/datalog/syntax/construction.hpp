// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_CONSTRUCTION_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_CONSTRUCTION_HPP_

#include "runir/kr/datalog/inputs/syntax/input_data.hpp"
#include "runir/kr/datalog/syntax/aggregate_builder.hpp"
#include "runir/kr/datalog/syntax/atom_builder.hpp"
#include "runir/kr/datalog/syntax/program_builder.hpp"
#include "runir/kr/datalog/syntax/relation_symbol_builder.hpp"
#include "runir/kr/datalog/syntax/repository.hpp"
#include "runir/kr/datalog/syntax/rule_builder.hpp"
#include "yggdrasil/formalism/builder.hpp"
#include "yggdrasil/formalism/interning.hpp"

#include <boost/mp11.hpp>

namespace runir::kr::datalog
{

void prepare_for_insert(const Repository& repository, urd::data<RelationSymbol>& data);

/// Requires as many terms as the relation's arity.
void prepare_for_insert(const Repository& repository, urd::data<Atom>& data);

/// Requires every variable of the negated atoms and comparisons, and the value of SUM, MIN and MAX, in a positive atom of
/// the aggregate, and a result that its atoms do not use.
void prepare_for_insert(const Repository& repository, urd::data<Aggregate>& data);

/// Requires a derived head with distinct variables, and every variable of the head, the negated atoms and the
/// comparisons in a positive atom or as an aggregate's result; the results are distinct and not in a positive atom.
void prepare_for_insert(const Repository& repository, urd::data<Rule>& data);

}  // namespace runir::kr::datalog

namespace runir::kr::datalog::inputs
{

/// Stores whether the input is static: its bound feature's flag.
void prepare_for_insert(const Repository& repository, urd::data<Input>& data);

}  // namespace runir::kr::datalog::inputs

#endif
