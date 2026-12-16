// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_SYNTACTIC_COMPLEXITY_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_SYNTACTIC_COMPLEXITY_HPP_

#include "runir/kr/description_logic/adaptors/syntax/syntactic_complexity.hpp"
#include "runir/kr/datalog/adaptors/syntax/program_view.hpp"
#include "runir/kr/measures/adaptors/syntax/feature_view.hpp"
#include "runir/kr/arithmetic/adaptors/syntax/feature_view.hpp"
#include "runir/kr/propositional/adaptors/syntax/feature_view.hpp"
#include "runir/kr/relational/adaptors/syntax/feature_view.hpp"
#include "runir/kr/indexicals/adaptors/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <cstddef>
#include <urd/elements/flat_containers.hpp>
#include <variant>

namespace runir::kr::features
{

/// A feature's complexity: its concrete feature's, in its language.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
std::size_t syntactic_complexity(const urd::index_view<Feature<FeatureTag>, C>& view)
{
    return std::visit([](auto feature) { return syntactic_complexity(feature); }, view.variant());
}

}  // namespace runir::kr::features

#endif
