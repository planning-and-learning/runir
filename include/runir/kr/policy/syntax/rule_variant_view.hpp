// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_RULE_VARIANT_VIEW_HPP_
#define RUNIR_KR_POLICY_SYNTAX_RULE_VARIANT_VIEW_HPP_

#include "runir/kr/policy/syntax/rule_variant_data.hpp"

#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{
template<typename V>
struct view_mixin<runir::kr::policy::RuleVariant, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    const auto& symbol() const noexcept { return self().template member<&urd::record_of<V>::symbol>(); }

    auto variant() const noexcept { return self().template member<&urd::record_of<V>::variant>(); }
};
}  // namespace urd

/// A rule of any kind: as its concrete rule.
template<>
struct fmt::formatter<runir::kr::policy::RuleVariantView> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::RuleVariantView& value, fmt::format_context& context) const;
};

#endif
