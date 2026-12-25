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
    const auto& name() const noexcept { return member<&record_of<V>::name>(*this); }
};

#endif
