// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTACTIC_COMPLEXITY_HPP_
#define RUNIR_KR_POLICY_SYNTACTIC_COMPLEXITY_HPP_

#include "runir/kr/policy/program_view.hpp"
#include "runir/kr/policy/feature_view.hpp"

#include <cstddef>
#include <urd/elements/flat_containers.hpp>
#include "runir/kr/dl/semantics/syntactic_complexity.hpp"
#include "runir/kr/policy/dl/feature_view.hpp"

namespace runir::kr::policy
{

template<runir::kr::policy::dl::FeatureTag FeatureTag, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<FeatureTag>, C>& view)
{ return runir::kr::dl::semantics::syntactic_complexity(view.feature()); }

template<runir::kr::policy::dl::FeatureTag FeatureTag, typename C>
std::size_t syntactic_complexity(const urd::index_view<Feature<FeatureTag>, C>& view)
{
    return std::visit([](auto feature) { return syntactic_complexity(feature); }, view.variant());
}

}  // namespace runir::kr::policy

namespace runir::kr::policy
{

template<typename C>
std::size_t syntactic_complexity(const urd::index_view<Module, C>& view)
{
    auto result = std::size_t { 0 };
    for (auto feature : view.template features<runir::kr::dl::ConceptTag>())
        result += runir::kr::policy::syntactic_complexity(feature);
    for (auto feature : view.template features<runir::kr::dl::RoleTag>())
        result += runir::kr::policy::syntactic_complexity(feature);
    for (auto feature : view.template features<runir::kr::dl::BooleanTag>())
        result += runir::kr::policy::syntactic_complexity(feature);
    for (auto feature : view.template features<runir::kr::dl::NumericalTag>())
        result += runir::kr::policy::syntactic_complexity(feature);
    for (auto feature : view.query_features())
        result += runir::kr::policy::syntactic_complexity(feature);
    return result;
}

template<typename C>
std::size_t syntactic_complexity(const urd::index_view<Program, C>& view)
{
    auto result = std::size_t { 0 };
    for (auto module_ : view.modules())
        result += syntactic_complexity(module_);
    return result;
}

}  // namespace runir::kr::policy

#endif
