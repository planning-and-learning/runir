// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_RULE_VARIANT_VIEW_HPP_
#define RUNIR_KR_PS_RULE_VARIANT_VIEW_HPP_

#include "runir/kr/ps/rule_variant_data.hpp"

#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>

namespace urd
{
template<runir::kr::ps::ProgramFamilyTag Family, typename V>
struct view_mixin<runir::kr::ps::Rule<Family>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    const auto& symbol() const noexcept { return self().template member<&urd::record_of<V>::symbol>(); }

    auto variant() const noexcept { return self().template member<&urd::record_of<V>::variant>(); }
};
}  // namespace urd

#endif
