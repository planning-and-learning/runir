// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_COMPATIBILITY_HPP_
#define RUNIR_KR_PS_BASE_COMPATIBILITY_HPP_

#include "runir/kr/ps/base/declarations.hpp"
#include "runir/kr/ps/base/rule_view.hpp"
#include "runir/kr/ps/base/sketch_view.hpp"
#include "runir/kr/ps/compatibility.hpp"
#include "runir/kr/ps/dl/compatibility.hpp"

#include <urd/elements/flat_containers.hpp>

namespace runir::kr::ps::base
{

template<tyr::TaskKind Kind, typename C, runir::kr::ps::dl::TransitionEvaluationContextConcept<BaseFamilyTag, Kind> Context>
bool is_compatible_with(urd::index_view<runir::kr::ps::Rule<runir::kr::BaseFamilyTag>, C> rule, Context& context)
{ return all_compatible<Kind, BaseFamilyTag>(rule.conditions(), context) && all_compatible<Kind, BaseFamilyTag>(rule.effects(), context); }

template<tyr::TaskKind Kind, typename C, runir::kr::ps::dl::TransitionEvaluationContextConcept<BaseFamilyTag, Kind> Context>
bool is_compatible_with(urd::index_view<runir::kr::ps::base::Sketch, C> sketch, Context& context)
{
    for (auto rule : sketch.rules())
        if (runir::kr::ps::base::is_compatible_with<Kind>(rule, context))
            return true;

    return false;
}

}  // namespace runir::kr::ps::base

#endif
