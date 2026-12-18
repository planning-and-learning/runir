// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_SYNTAX_CONSTRUCTION_HPP_
#define RUNIR_KR_MEASURES_SYNTAX_CONSTRUCTION_HPP_

#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/repository.hpp"
#include "runir/kr/measures/syntax/repository.hpp"

// prepare_for_insert: what the repository runs on a record before interning it (found by ADL; seen only by the source that
// instantiates the repository's inserts and finds, src/kr/measures/syntax/repository.cpp). It stores whether the record
// is static (constant for a fixed task): from its operands' stored flags, an input's from its bound feature's.

namespace runir::kr::measures
{

template<typename Tag>
void prepare_for_insert(const Repository& repository, urd::data<Measure<Tag>>& data)
{ data.is_static = repository.view(data.operand).is_static(); }

}  // namespace runir::kr::measures

namespace runir::kr::measures::inputs
{

inline void prepare_for_insert(const Repository& repository, urd::data<Input>& data)
{
    data.is_static =
        repository.features().view(urd::index<runir::kr::features::Feature<runir::kr::features::RelationTag>>(data.feature.value)).is_static();
}

}  // namespace runir::kr::measures::inputs

#endif
