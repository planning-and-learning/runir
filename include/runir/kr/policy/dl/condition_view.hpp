// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DL_CONDITION_VIEW_HPP_
#define RUNIR_KR_POLICY_DL_CONDITION_VIEW_HPP_

#include "runir/kr/policy/dl/condition_data.hpp"
#include "runir/kr/policy/dl/feature_view.hpp"
#include "runir/kr/policy/feature_view.hpp"

#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>

namespace urd
{
template<runir::kr::policy::dl::FeatureTag FeatureTag, runir::kr::policy::dl::ConditionObservationTag<FeatureTag> ObservationTag, typename V>
struct view_mixin<runir::kr::policy::ConcreteCondition<FeatureTag, ObservationTag>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto feature() const noexcept { return self().template member<&urd::record_of<V>::feature>(); }
};
}  // namespace urd

#endif
