// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/syntax/formatter.hpp"

#include "runir/kr/description_logic/declarations_instantiations.hpp"
#include "runir/kr/description_logic/inputs/syntax/input_view.hpp"
#include "runir/kr/description_logic/semantics/constructor_view.hpp"
#include "runir/kr/description_logic/semantics/denotation_view.hpp"
#include "runir/kr/description_logic/syntax/formatter.hpp"
#include "runir/kr/policy/syntax/condition_view.hpp"
#include "runir/kr/policy/syntax/effect_view.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/policy/semantics/proof_status.hpp"

#include <algorithm>
#include <fmt/format.h>
#include <optional>
#include <string>
#include <tyr/formalism/declarations_instantiations.hpp>
#include <urd/format.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <variant>
#include <yggdrasil/formatting/cista_formatters.hpp>

namespace rk = runir::kr;
namespace rp = runir::kr::policy;

template<runir::kr::features::FeatureTag FeatureTag, rp::ConditionObservationTag<FeatureTag> ObservationTag>
fmt::format_context::iterator fmt::formatter<urd::index_view<rp::ConcreteCondition<FeatureTag, ObservationTag>, rk::policy::Repository>>::format(
    const urd::index_view<rp::ConcreteCondition<FeatureTag, ObservationTag>, rk::policy::Repository>& value,
    fmt::format_context& context) const
{
    return fmt::format_to(context.out(),
                          "({} {})",
                          ObservationTag::keyword,
                          value.feature().symbol());
}

template<runir::kr::features::FeatureTag FeatureTag, rp::EffectObservationTag<FeatureTag> ObservationTag>
fmt::format_context::iterator fmt::formatter<urd::index_view<rp::ConcreteEffect<FeatureTag, ObservationTag>, rk::policy::Repository>>::format(
    const urd::index_view<rp::ConcreteEffect<FeatureTag, ObservationTag>, rk::policy::Repository>& value,
    fmt::format_context& context) const
{
    return fmt::format_to(context.out(),
                          "({} {})",
                          ObservationTag::keyword,
                          value.feature().symbol());
}

fmt::format_context::iterator fmt::formatter<rp::ProofStatus>::format(rp::ProofStatus value, fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", rp::to_string(value)); }

fmt::format_context::iterator fmt::formatter<urd::data<rp::ProgramProofEdgeLabel>>::format(const urd::data<rp::ProgramProofEdgeLabel>& value,
                                                                                                   fmt::format_context& context) const
{
    if (value.rule)
        return fmt::format_to(context.out(), "rule={}", value.rule->symbol());
    return fmt::format_to(context.out(), "rule=<none>");
}

// The conditions and effects over the policy repository.
template struct fmt::formatter<urd::index_view<rp::ConcreteCondition<runir::kr::features::BooleanTag, rp::Positive>, rk::policy::Repository>>;
template struct fmt::formatter<urd::index_view<rp::ConcreteCondition<runir::kr::features::BooleanTag, rp::Negative>, rk::policy::Repository>>;
template struct fmt::formatter<urd::index_view<rp::ConcreteCondition<runir::kr::features::NumericalTag, rp::EqualZero>, rk::policy::Repository>>;
template struct fmt::formatter<urd::index_view<rp::ConcreteCondition<runir::kr::features::NumericalTag, rp::GreaterZero>, rk::policy::Repository>>;
template struct fmt::formatter<urd::index_view<rp::ConcreteEffect<runir::kr::features::BooleanTag, rp::Positive>, rk::policy::Repository>>;
template struct fmt::formatter<urd::index_view<rp::ConcreteEffect<runir::kr::features::BooleanTag, rp::Negative>, rk::policy::Repository>>;
template struct fmt::formatter<urd::index_view<rp::ConcreteEffect<runir::kr::features::BooleanTag, rp::Unchanged>, rk::policy::Repository>>;
template struct fmt::formatter<urd::index_view<rp::ConcreteEffect<runir::kr::features::NumericalTag, rp::Increases>, rk::policy::Repository>>;
template struct fmt::formatter<urd::index_view<rp::ConcreteEffect<runir::kr::features::NumericalTag, rp::Decreases>, rk::policy::Repository>>;
template struct fmt::formatter<urd::index_view<rp::ConcreteEffect<runir::kr::features::NumericalTag, rp::Unchanged>, rk::policy::Repository>>;
template struct fmt::formatter<urd::data<rp::ProgramProofEdgeLabel>>;

