// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_REGISTERS_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_REGISTERS_HPP_

#include "runir/kr/features/dl/syntax/registers.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <urd/elements/flat_containers.hpp>
#include <variant>

namespace runir::kr::features
{

/// Whether a feature reads the register `reg`: whether its concrete feature does, in its language.
template<runir::kr::features::FeatureTag FeatureTag, typename C, runir::kr::dl::CategoryTag Category>
bool reads_register(urd::index_view<Feature<FeatureTag>, C> feature, runir::kr::dl::RegisterIdentifier<Category> reg)
{
    return std::visit([&](auto concrete) { return reads_register(concrete, reg); }, feature.variant());
}

/// Whether a feature reads an indexical (a register or an argument): whether its concrete feature does, in its
/// language. Such a feature's value depends on the activation it is evaluated in.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
bool reads_indexical(urd::index_view<Feature<FeatureTag>, C> feature)
{
    return std::visit([](auto concrete) { return reads_indexical(concrete); }, feature.variant());
}

}  // namespace runir::kr::features

#endif
