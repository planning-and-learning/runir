// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_CONDITION_VIEW_HPP_
#define RUNIR_KR_POLICY_SYNTAX_CONDITION_VIEW_HPP_

#include "runir/kr/policy/syntax/condition_data.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_view.hpp"
#include "runir/kr/datalog/outputs/syntax/feature_view.hpp"
#include "runir/kr/measures/outputs/syntax/feature_view.hpp"
#include "runir/kr/relational/outputs/syntax/feature_view.hpp"
#include "runir/kr/indexicals/outputs/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{
template<runir::kr::features::FeatureTag FeatureTag, runir::kr::policy::ConditionObservationTag<FeatureTag> ObservationTag, typename V>
struct view_mixin<runir::kr::policy::ConcreteCondition<FeatureTag, ObservationTag>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto feature() const noexcept { return self().template member<&urd::record_of<V>::feature>(); }
};
}  // namespace urd

/// A condition: (observation feature-symbol).
template<runir::kr::features::FeatureTag FeatureTag, runir::kr::policy::ConditionObservationTag<FeatureTag> ObservationTag>
struct fmt::formatter<urd::index_view<runir::kr::policy::ConcreteCondition<FeatureTag, ObservationTag>, runir::kr::policy::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::policy::ConcreteCondition<FeatureTag, ObservationTag>, runir::kr::policy::Repository>& value,
                                         fmt::format_context& context) const;
};

#endif
