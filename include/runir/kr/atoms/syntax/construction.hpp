// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ATOMS_SYNTAX_CONSTRUCTION_HPP_
#define RUNIR_KR_ATOMS_SYNTAX_CONSTRUCTION_HPP_

// The hook ygg's keyed insert runs before interning a record (found by ADL; seen by the source that instantiates the
// repository's inserts, src/kr/atoms/syntax/repository.cpp). It stores whether the record is static (constant for a
// fixed task): a static predicate's atoms in the state, and every goal's.

#include "runir/kr/atoms/syntax/repository.hpp"

namespace runir::kr::atoms
{

template<tyr::formalism::FactKind K>
void prepare_for_insert(const Repository&, urd::data<Atom<AtomicStateTag<K>>>& data)
{ data.is_static = std::same_as<K, tyr::formalism::StaticTag>; }

template<tyr::formalism::FactKind K>
void prepare_for_insert(const Repository&, urd::data<Atom<AtomicGoalTag<K>>>& data)
{ data.is_static = true; }

}  // namespace runir::kr::atoms

#endif
