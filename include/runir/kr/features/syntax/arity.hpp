// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_ARITY_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_ARITY_HPP_

#include "runir/kr/features/languages_syntax.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <cstddef>
#include <variant>

namespace runir::kr::features
{

/// The arity of a relation feature's tuples: its concrete feature's, in its language.
template<typename C>
std::size_t arity(const urd::index_view<Feature<RelationTag>, C>& view)
{
    return std::visit([](auto feature) { return arity(feature); }, view.variant());
}

}  // namespace runir::kr::features

#endif
