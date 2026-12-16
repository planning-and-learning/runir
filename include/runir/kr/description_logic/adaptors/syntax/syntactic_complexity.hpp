// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_SYNTAX_SYNTACTIC_COMPLEXITY_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_SYNTAX_SYNTACTIC_COMPLEXITY_HPP_

#include "runir/kr/description_logic/semantics/syntactic_complexity.hpp"
#include "runir/kr/description_logic/adaptors/syntax/feature_view.hpp"

#include <cstddef>
#include <variant>
#include <urd/elements/flat_containers.hpp>

namespace runir::kr::description_logic::adaptors
{

/// A DL feature's complexity: its DL expression's.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<FeatureTag>, C>& view)
{ return std::visit([](auto expression) { return runir::kr::description_logic::semantics::syntactic_complexity(expression); }, view.feature()); }

}  // namespace runir::kr::description_logic::adaptors

#endif
