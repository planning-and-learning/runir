// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_RULE_BUILDER_HPP_
#define RUNIR_KR_PS_BASE_RULE_BUILDER_HPP_

#include "runir/kr/ps/base/rule_data.hpp"
#include "runir/kr/ps/base/rule_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace urd
{

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::ps::Rule<runir::kr::BaseFamilyTag>, C>
{
    urd::key<runir::kr::ps::Rule<runir::kr::BaseFamilyTag>> index;
    urd::flat_string symbol;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::ps::detail::PsConcreteConditionTypes<runir::kr::BaseFamilyTag>, C>>> conditions;
    urd::Store<urd::sequence<urd::child_variant<runir::kr::ps::detail::PsConcreteEffectTypes<runir::kr::BaseFamilyTag>, C>>> effects;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"symbol", &builder::symbol>, urd::field<"conditions", &builder::conditions>, urd::field<"effects", &builder::effects>> {}; }
};

}  // namespace urd

#endif
