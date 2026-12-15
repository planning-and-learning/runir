// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_MODULE_SYMBOL_VIEW_HPP_
#define RUNIR_KR_POLICY_SYNTAX_MODULE_SYMBOL_VIEW_HPP_

#include "runir/kr/policy/syntax/module_symbol_data.hpp"

#include <tuple>
#include <yggdrasil/formalism/declarations.hpp>

template<typename V>
struct urd::view_mixin<runir::kr::policy::ModuleSymbol, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    const auto& name() const noexcept { return self().template member<&urd::record_of<V>::name>(); }
};

#endif
