// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_CONSTRUCTION_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_CONSTRUCTION_HPP_

#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/repository.hpp"
#include "runir/kr/propositional/syntax/repository.hpp"

#include <concepts>
#include <variant>

// prepare_for_insert: what the repository runs on a record before interning it (found by ADL; seen only by the source that
// instantiates the repository's inserts and finds, src/kr/propositional/syntax/repository.cpp). It stores whether the record
// is static (constant for a fixed task): from its operands' stored flags, an input's from its bound feature's.

namespace runir::kr::propositional
{

/// Whether an operand (a flat variant of indices) is static: its record's stored flag.
template<typename Operand>
bool operand_is_static(const Operand& operand, const Repository& repository)
{ return std::visit([](auto view) { return view.is_static(); }, urd::resolve(operand, repository)); }

template<tyr::formalism::FactKind K>
void prepare_for_insert(const Repository&, urd::data<Atom<AtomicStateTag<K>>>& data)
{ data.is_static = std::same_as<K, tyr::formalism::StaticTag>; }

template<tyr::formalism::FactKind K>
void prepare_for_insert(const Repository&, urd::data<Atom<AtomicGoalTag<K>>>& data)
{ data.is_static = true; }

inline void prepare_for_insert(const Repository&, urd::data<Constant>& data) { data.is_static = true; }

inline void prepare_for_insert(const Repository& repository, urd::data<Not>& data) { data.is_static = operand_is_static(data.operand, repository); }

template<OperatorKind O>
void prepare_for_insert(const Repository& repository, urd::data<BinaryOperator<O>>& data)
{ data.is_static = operand_is_static(data.left_operand, repository) && operand_is_static(data.right_operand, repository); }

}  // namespace runir::kr::propositional

namespace runir::kr::propositional::inputs
{

inline void prepare_for_insert(const Repository& repository, urd::data<Input>& data)
{
    data.is_static =
        repository.features().view(urd::index<runir::kr::features::Feature<runir::kr::features::BooleanTag>>(data.feature.value)).is_static();
}

}  // namespace runir::kr::propositional::inputs

#endif
