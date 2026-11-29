// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "detail.hpp"
#include "runir/kr/ps/base/repository.hpp"
#include "runir/kr/ps/base/sketch_view.hpp"
#include "runir/kr/ps/dl/condition_view.hpp"
#include "runir/kr/ps/dl/effect_view.hpp"

namespace runir::kr::ps::base::dl::detail
{
namespace
{

ps::dl::RuleProfile make_rule_profile(SketchView sketch, RuleView rule)
{
    auto profile = ps::dl::RuleProfile(sketch.features<runir::kr::dl::BooleanTag>().size(), sketch.features<runir::kr::dl::NumericalTag>().size());
    for (auto condition : rule.conditions())
        std::visit([&](auto concrete) { ps::detail::record_condition(sketch, profile, concrete); }, condition);
    for (auto effect : rule.effects())
        std::visit([&](auto concrete) { ps::detail::record_effect(sketch, profile, concrete); }, effect);
    return profile;
}

}  // namespace

Analysis analyze_sketch(SketchView sketch)
{
    auto analysis = Analysis {
        {},
        runir::kr::ps::detail::QualitativePolicy(1, sketch.features<runir::kr::dl::BooleanTag>().size(), sketch.features<runir::kr::dl::NumericalTag>().size())
    };

    for (auto rule : sketch.rules())
    {
        analysis.rules.push_back(rule);
        analysis.policy.rule_profiles.push_back(make_rule_profile(sketch, rule));
    }
    runir::kr::ps::detail::validate_policy(analysis.policy);
    return analysis;
}

}  // namespace runir::kr::ps::base::dl::detail
