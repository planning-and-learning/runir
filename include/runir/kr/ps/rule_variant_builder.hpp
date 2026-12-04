// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_RULE_VARIANT_BUILDER_HPP_
#define RUNIR_KR_PS_RULE_VARIANT_BUILDER_HPP_

#include "runir/kr/ps/rule_variant_data.hpp"
#include "runir/kr/ps/rule_variant_view.hpp"

#include <optional>
#include <urd/elements/pack.hpp>
#include <urd/elements/children.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<runir::kr::ps::ProgramFamilyTag Family, typename C>
struct builder<runir::kr::ps::Rule<Family>, C>
{
    urd::key<runir::kr::ps::Rule<Family>> index;
    urd::flat_string symbol;
    urd::child_variant<typename runir::kr::ps::FamilyTypes<Family>::ConcreteRuleTypes, C> variant;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"symbol", &builder::symbol>, urd::field<"variant", &builder::variant>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::symbol, &builder::variant> {}; }
};

}  // namespace urd

#endif
