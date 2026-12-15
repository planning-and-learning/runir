// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_RULE_VARIANT_BUILDER_HPP_
#define RUNIR_KR_POLICY_SYNTAX_RULE_VARIANT_BUILDER_HPP_

#include "runir/kr/policy/syntax/rule_variant_data.hpp"
#include "runir/kr/policy/syntax/rule_variant_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::RuleVariant, C>
{
    urd::key<runir::kr::policy::RuleVariant> index;
    urd::flat_string symbol;
    urd::child_variant<runir::kr::policy::ConcreteRuleTypes, C> variant;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"symbol", &builder::symbol>, urd::field<"variant", &builder::variant>> {}; }
};

}  // namespace urd

#endif
