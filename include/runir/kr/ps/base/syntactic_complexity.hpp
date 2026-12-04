// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_SYNTACTIC_COMPLEXITY_HPP_
#define RUNIR_KR_PS_BASE_SYNTACTIC_COMPLEXITY_HPP_

#include "runir/kr/ps/base/sketch_view.hpp"
#include "runir/kr/ps/feature_view.hpp"
#include "runir/kr/ps/syntactic_complexity.hpp"

#include <cstddef>
#include <urd/elements/flat_containers.hpp>

namespace runir::kr::ps::base
{

template<typename C>
std::size_t syntactic_complexity(const urd::index_view<runir::kr::ps::base::Sketch, C>& view)
{
    auto result = std::size_t { 0 };
    for (auto feature : view.template features<runir::kr::dl::BooleanTag>())
        result += runir::kr::ps::syntactic_complexity(feature);
    for (auto feature : view.template features<runir::kr::dl::NumericalTag>())
        result += runir::kr::ps::syntactic_complexity(feature);
    return result;
}

}  // namespace runir::kr::ps::base

#endif
