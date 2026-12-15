// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_CONDITION_BUILDER_HPP_
#define RUNIR_KR_POLICY_SYNTAX_CONDITION_BUILDER_HPP_

#include "runir/kr/policy/syntax/condition_data.hpp"
#include "runir/kr/policy/syntax/condition_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of ConcreteCondition: its record's members, each the counterpart of its record's.
template<runir::kr::features::FeatureTag FeatureTag, runir::kr::policy::ConditionObservationTag<FeatureTag> ObservationTag, typename C>
struct builder<runir::kr::policy::ConcreteCondition<FeatureTag, ObservationTag>, C>
{
    urd::key<runir::kr::policy::ConcreteCondition<FeatureTag, ObservationTag>> index;
    urd::child<runir::kr::features::Feature<FeatureTag>, C> feature;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &builder::feature>> {}; }
};

}  // namespace urd

#endif
