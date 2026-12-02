// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_CANONICALIZATION_HPP_
#define RUNIR_KR_PS_BASE_CANONICALIZATION_HPP_

#include "runir/kr/ps/base/declarations.hpp"
#include "runir/kr/ps/base/rule_data.hpp"
#include "runir/kr/ps/base/sketch_data.hpp"

#include <urd/elements/canonical.hpp>

namespace runir::kr::ps
{

inline bool is_canonical(const urd::data<Rule<runir::kr::BaseFamilyTag>>& data) noexcept
{ return urd::is_canonical(data.conditions) && urd::is_canonical(data.effects); }

inline void canonicalize(urd::data<Rule<runir::kr::BaseFamilyTag>>& data)
{
    urd::canonicalize(data.conditions);
    urd::canonicalize(data.effects);
}

}  // namespace runir::kr::ps

namespace runir::kr::ps::base
{

inline bool is_canonical(const urd::data<Sketch>& data) noexcept { return urd::is_canonical(data.rules); }

inline void canonicalize(urd::data<Sketch>& data) { urd::canonicalize(data.rules); }

}  // namespace runir::kr::ps::base

#endif
