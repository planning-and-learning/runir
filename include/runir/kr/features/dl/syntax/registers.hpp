// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_DL_SYNTAX_REGISTERS_HPP_
#define RUNIR_KR_FEATURES_DL_SYNTAX_REGISTERS_HPP_

#include "runir/kr/features/dl/syntax/feature_view.hpp"
#include "runir/kr/features/dl/syntax/registers_detail.hpp"

#include <urd/elements/flat_containers.hpp>

namespace runir::kr::features::dl
{

/// Whether a DL feature reads the register `reg`: whether its expression holds a register constructor of it.
template<runir::kr::features::FeatureTag FeatureTag, typename C, runir::kr::dl::CategoryTag Category>
bool reads_register(urd::index_view<ConcreteFeature<FeatureTag>, C> feature, runir::kr::dl::RegisterIdentifier<Category> reg)
{ return detail::references_register<Category>(feature.feature(), reg); }

/// Whether a DL feature reads an indexical: whether its expression holds a register or an argument constructor.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
bool reads_indexical(urd::index_view<ConcreteFeature<FeatureTag>, C> feature)
{ return detail::references_indexical(feature.feature()); }

}  // namespace runir::kr::features::dl

#endif
