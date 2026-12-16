// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_SYNTAX_INPUTS_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_SYNTAX_INPUTS_HPP_

#include "runir/kr/description_logic/syntax/inputs.hpp"
#include "runir/kr/description_logic/adaptors/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <urd/elements/view.hpp>

namespace runir::kr::description_logic::adaptors
{

/// Calls `visit` with the feature each input of a DL feature is bound to.
template<runir::kr::features::FeatureTag FeatureTag, typename C, typename Visit>
void for_each_bound_feature(urd::index_view<ConcreteFeature<FeatureTag>, C> feature, Visit&& visit)
{
    runir::kr::description_logic::for_each_input(feature.feature(),
                                  [&]<typename Category, typename D>(urd::index_view<runir::kr::description_logic::Input<Category>, D> input)
                                  { visit(input.feature()); });
}

}  // namespace runir::kr::description_logic::adaptors

#endif
