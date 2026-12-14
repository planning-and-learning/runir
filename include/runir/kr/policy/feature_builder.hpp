// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_FEATURE_BUILDER_HPP_
#define RUNIR_KR_POLICY_FEATURE_BUILDER_HPP_

#include "runir/kr/policy/feature_data.hpp"
#include "runir/kr/policy/feature_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Feature: its record's members, each the counterpart of its record's.
template<runir::kr::policy::dl::FeatureTag FeatureTag, typename C>
struct builder<runir::kr::policy::Feature<FeatureTag>, C>
{
    urd::key<runir::kr::policy::Feature<FeatureTag>> index;
    std::variant<urd::child<runir::kr::policy::ConcreteFeature<FeatureTag>, C>> variant;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"variant", &builder::variant>> {}; }
};

}  // namespace urd

#endif
