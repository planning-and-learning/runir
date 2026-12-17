// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_SYNTAX_SYNTACTIC_COMPLEXITY_HPP_
#define RUNIR_KR_CLASSIFIER_SYNTAX_SYNTACTIC_COMPLEXITY_HPP_

#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/syntactic_complexity.hpp"
#include "runir/kr/classifier/syntax/classifier_view.hpp"

#include <cstddef>
#include <urd/elements/flat_containers.hpp>

namespace runir::kr::classifier
{

template<typename C>
std::size_t syntactic_complexity(const urd::index_view<Classifier, C>& view)
{
    auto result = std::size_t { 0 };
    for (auto feature : view.features())
        result += runir::kr::features::syntactic_complexity(feature);
    return result;
}

}  // namespace runir::kr::classifier

#endif
